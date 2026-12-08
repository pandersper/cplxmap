export module control:computing;
import :runtime;

import model;

// * Counter, Computer and Manager interfaces

/** Counter
*/
class Counter
{
public:
  Counter() = default;
    
  unsigned int get() const;    
  void increment();   
  void reset();
    
private:
  mutable std::shared_mutex m_mutex;
  unsigned int m_value {};
};

/** Computer
*/
template<std::floating_point T> class Computer
{
public:

  Computer() = delete;
  Computer(std::size_t id, const Functor<T>& functor, const s_ptr<range_t<T>>& range_ptr);

  ~Computer() = default;
  Computer(const Computer<T>& copied) = delete;
  Computer<T>& operator=(const Computer<T>& copied) = delete;   
  Computer(Computer<T>&& moved);
  Computer<T>& operator=(Computer<T>&& moved) = delete;
  
  void routine();

  void set_map(const Functor<T>& functor);
  void update_map_parameters(const struct_t<T>& params);
    
  void set_subdomain(const path_t<T>& subdomain, std::size_t index, std::size_t range_index);
  void write_subdomain(const path_t<T>& subdomain, std::size_t index, std::size_t range_index);
  void clear_subdomains();    
            
  void set_stop_source(std::stop_source stop_source);
  void terminate();

  friend const std::string to_string<T>(const Computer<T>& computer);
  
private:
    
  std::size_t m_id;
    
  Functor<T> m_functor;

  set_t<T> m_subdomains { set_t<T>(1, path_t<T>(1)) };

  map_t m_subranges { map_t() };
  s_ptr<range_t<T>> m_range_ptr;
    
  bool m_terminated {false};
  std::stop_source m_stop_source;
};

/** Manager
*/
export {
    
  template<std::floating_point T> class Manager
  {
  public:

    static inline std::size_t THREADS { std::thread::hardware_concurrency() };
    static inline std::size_t SUBDOMAINS { debug::SUBDOMAINS };
    
    static inline Counter iterations;    
    static inline Counter computing;

    // Sempahores are not copy constructible so one size has to fit all
    static inline std::counting_semaphore waiting_sem { static_cast<std::ptrdiff_t>(debug::SEMAPHORE) };
    static inline std::counting_semaphore done_sem    { static_cast<std::ptrdiff_t>(debug::SEMAPHORE) };
    
    Manager(const s_ptr<Context<T>>& context_ptr) : m_context_ptr {context_ptr}
    {
      setup_computers();      
      InitializeSets(Manager<T>::THREADS, Manager<T>::SUBDOMAINS);
      routines_unto_threads();
    }
    
    explicit Manager() : m_context_ptr { std::make_shared<Context<T>>() }
    {
      setup_computers();      
      InitializeSets(Manager<T>::THREADS, Manager<T>::SUBDOMAINS);
      routines_unto_threads();
    }

    Manager(int i) { }

    ~Manager()
    {
      if (debug::EXECUTIVE) std::println("Manager destructed");
    }

    s_ptr<Context<T>> const GetContext() const
    {
      return m_context_ptr;
    }
    
    s_ptr<params_t<T>> const GetDomainParametersPtr() const
    {
      return m_context_ptr->m_domain_ptr->GetParametersPtr()->get_ptr();
    }

    s_ptr<params_t<T>> const GetMapParametersPtr() const
    {
      return m_context_ptr->GetMapParametersPtr()->get_ptr();
    }     
    
    bool IsOk() { return true; }
    bool HasDefaultConfiguration() { return true; }
    
    void InitializeSets(const std::size_t threads, const std::size_t subdomains);

    void ReconfigureThreading(std::size_t threads);
    void ReconfigureSubdomains(std::size_t subdomains);
    void ReconfigureResolution(unsigned resolution);
        
    void UpdateMapParameters();
    void WriteMapParameters(const struct_t<T>& params);
    void DisplayRange() const;

    void Iterate();
    void Terminate();
    void Join();

    friend const std::string to_string<T>(const Manager<T>& manager);
    
  private:

    std::vector<Computer<T>> m_computers;
    std::vector<std::jthread> m_threads;
    
    s_ptr<Context<T>> const m_context_ptr;

    void routines_unto_threads();    
    void update_all();

    void resample_domain();
    void reread_functor();
    void reset_range();
    void fast_resample_domain();
    
    void release_waiting();
    void release_done();
    void await_done();

    void setup_computers();
    void acquire_all();    
  };
}

// * Counter implementation
 
unsigned int Counter::get() const
{
  std::shared_lock lock(m_mutex);
  return m_value;
}
    
void Counter::increment()
{
  std::unique_lock lock(m_mutex);
  ++m_value;
}

void Counter::reset()
{
  std::unique_lock lock(m_mutex);
  m_value = 0;
}

// * Computer implementation
// *      Constructors 

template<std::floating_point T>
Computer<T>::Computer(std::size_t id, const Functor<T>& functor, const s_ptr<range_t<T>>& range_ptr) :
  m_id {id}, m_functor {functor}, m_range_ptr {range_ptr}
{
  if (debug::EXECUTIVE) std::println("Computer {}  setup.", m_id);
}

template<std::floating_point T>
Computer<T>::Computer(Computer<T>&& moved) :
  m_id {moved.m_id}, m_functor {moved.m_functor},
  m_subdomains {moved.m_subdomains}, m_subranges {moved.m_subranges},
  m_range_ptr { std::move(moved.m_range_ptr) }
{}

// *      Used in module only
template<std::floating_point T>
void Computer<T>::routine()
{
  if (debug::EXECUTIVE) std::println("Routine {} starting.", m_id);

  while (true)
    {
      if (m_terminated)
	{
	  if (debug::EXECUTIVE) std::println("Computer terminated. Requesting stop for thread {}, exiting.", m_id);
	  m_stop_source.request_stop();
	  break;
	}
      else
	{
	  Manager<T>::waiting_sem.acquire();  // wait for compute entry
	  Manager<T>::computing.increment();
	    
	  set_t<T>& range = m_range_ptr->m_range;
		
	  for (const auto& [domain_id, range_id] : m_subranges)
	    {
	      path_t<T>& subdomain {m_subdomains[domain_id]};
		
	      for (std::size_t i {0}; i < subdomain.size(); ++i)
		range[range_id][i] = m_functor(subdomain[i]);
	    }

	  Manager<T>::iterations.increment();
	  Manager<T>::done_sem.acquire();  // wait for new round
	}	    
    }
    
  if (debug::EXECUTIVE) std::print("cid: {} exited.\n", m_id);
}
   
template<std::floating_point T>
void Computer<T>::set_map(const Functor<T>& functor)
{
  m_functor = functor;
}

template<std::floating_point T>
void Computer<T>::update_map_parameters(const struct_t<T>& params)
{
  m_functor.WriteParameters(params);
}

template<std::floating_point T>
void Computer<T>::set_subdomain(const path_t<T>& subdomain, std::size_t index, std::size_t range_index)
{
  if (index < m_subdomains.size())
    m_subdomains[index] = subdomain;
  else
    if (index == m_subdomains.size())
      m_subdomains.push_back(subdomain);
    else
      throw ManagerException("Subdomain not added in sequence.");

  m_subranges[index] = range_index;
}

template<std::floating_point T>
void Computer<T>::write_subdomain(const path_t<T>& subdomain, std::size_t index, std::size_t range_index)
{
  m_subdomains[index] = subdomain;
  m_subranges[index] = range_index;
}

template<std::floating_point T>
void Computer<T>::clear_subdomains()
{
  m_subdomains = set_t<T>();
  m_subranges = map_t();
}
        
template<std::floating_point T>
void Computer<T>::set_stop_source(std::stop_source stop_source)
{
  m_stop_source = stop_source;
}
    
template<std::floating_point T>
void Computer<T>::terminate()
{
  m_terminated = true;
}

// * Manager exported implementation
// *      Initialisations and reconfigurations 
  
template<std::floating_point T>
void Manager<T>::ReconfigureThreading(const std::size_t threads)
{
  Terminate();
  Iterate();
  Join();
  InitializeSets(threads, Manager<T>::SUBDOMAINS);
  routines_unto_threads();
}
  
template<std::floating_point T>
void Manager<T>::ReconfigureSubdomains(const std::size_t subdomains)
{
  InitializeSets(Manager<T>::THREADS, subdomains);   // Computers's routines are existing threads
}

template<std::floating_point T>
void Manager<T>::ReconfigureResolution(unsigned resolution)
{
  m_context_ptr->SetResolution(resolution);
  update_all();
}
  
template<std::floating_point T>
void Manager<T>::InitializeSets(const std::size_t threads, const std::size_t _parts)
{
  std::size_t parts { _parts };
    
  if (parts < threads) // If strangely called with fewer subdomains than threads
    {
      Manager<T>::SUBDOMAINS = threads;
	
      if (debug::EXECUTIVE)
	std::println("Increasing number of subdomains to number of threads. {} -> {}.",
		     parts, Manager<T>::SUBDOMAINS);
	
      parts = threads;
    }

  if (Manager<T>::THREADS == threads && Manager<T>::SUBDOMAINS == parts) // Computer and subdomains
    {
      if (debug::EXECUTIVE)
	std::println("Manager: same threads and subdomains. Reread only.");
    }
  else
    {
      if (Manager<T>::THREADS != threads)
	{
	  if (debug::EXECUTIVE)
	    std::println("Manager: new threading: {} ->  {} threads.", Manager<T>::THREADS, threads);
	    
	  Manager<T>::THREADS = threads;
	    
	  setup_computers();	    
	}
	
      if (Manager<T>::SUBDOMAINS != parts)
	{
	  Manager<T>::SUBDOMAINS = parts;
	    
	  if (debug::EXECUTIVE)
	    std::println("Manager: subdomains change, {} computers with {}x{} subdomains.",
			 Manager<T>::THREADS, Manager<T>::SUBDOMAINS,
			 m_context_ptr->m_domain_ptr->GetResolution());
	}	
    }

  update_all();    
}

// *      Updates
  
template<std::floating_point T>
void Manager<T>::resample_domain()
{
  const std::size_t parts { Manager<T>::SUBDOMAINS };
  const std::size_t threads { Manager<T>::THREADS };
    
  const set_t<T> domain_sampled { m_context_ptr->ResampleDomain(parts) };

  if (debug::EXECUTIVE)
    std::print("Resampled domain. Setting {}x{} domains in {} computers ... ",
	       domain_sampled.size(), domain_sampled[0].size(), m_computers.size());    
    
  for (std::size_t iter {0}; iter < threads; iter++) m_computers[iter].clear_subdomains();
    
  for (std::size_t iter {0}; iter < parts; iter++)
    m_computers[iter%threads].set_subdomain(domain_sampled[iter], iter/threads, iter);

  if (debug::EXECUTIVE) std::print("done.\n");
}

template<std::floating_point T>
void Manager<T>::fast_resample_domain()
{
  const std::size_t parts { Manager<T>::SUBDOMAINS };
  const std::size_t threads { Manager<T>::THREADS };
    
  const set_t<T> domain_sampled { m_context_ptr->m_domain_ptr->homotopic_representation(parts) };

  if (debug::EXECUTIVE)
    std::print("Resampled same-size domain. Direct write {}x{} domains into {} computers ... ",
	       domain_sampled.size(), domain_sampled[0].size(), m_computers.size());    
  for (std::size_t iter {0}; iter < parts; iter++)
    m_computers[iter%threads].write_subdomain(domain_sampled[iter], iter/threads, iter);

  if (debug::EXECUTIVE) std::print("done.\n");
}
  
template<std::floating_point T>
void Manager<T>::UpdateMapParameters()
{
  if (debug::SEMIFREQUENT) std::print("Updating all parameters ... ");

  const struct_t<T>& params = (*(m_context_ptr->GetMapParametersPtr())).m_values;
    
  for (std::size_t i {0}; i < Manager<T>::THREADS; ++i)
    m_computers[i].update_map_parameters(params);

  if (debug::SEMIFREQUENT) std::print("done.\n");
}

template<std::floating_point T>
void Manager<T>::WriteMapParameters(const struct_t<T>& params)
{
  if (debug::SEMIFREQUENT) std::print("Direct write all parameters ... ");

  for (std::size_t i {0}; i < Manager<T>::THREADS; ++i)
    m_computers[i].update_map_parameters(params);

  if (debug::SEMIFREQUENT) std::print("done.\n");
}

// *      Controls
  
template<std::floating_point T>
void Manager<T>::Iterate()
{
  release_waiting();
  await_done();
  release_done();
}
  
template<std::floating_point T>
void Manager<T>::Terminate()
{
  if (debug::EXECUTIVE) std::println("Terminating threads.");
    
  for (auto& computer : m_computers)
    computer.terminate();

}
    
template<std::floating_point T>
void Manager<T>::Join()
{
  release_waiting();
  release_done();

  if (debug::EXECUTIVE) std::println(" <<< Joining threads ... ");
    
  for (auto& thread : m_threads)
    thread.join();
    
  if (debug::EXECUTIVE) std::println(" <<< ... all threads done.");
}

template<std::floating_point T>
void Manager<T>::DisplayRange() const
{
  range_t<T> range = *(m_context_ptr->GetRangePtr());
    
  std::println("Range:\n{}", debug::to_string(range.m_range));
}

// *      Used in module only
template<std::floating_point T>
void Manager<T>::routines_unto_threads()
{
  if (debug::EXECUTIVE) std::osyncstream(std::cout) << "Introducing routines ... \n";

  m_threads.clear();
    
  for (std::size_t i {0}; i < Manager<T>::THREADS; ++i)
    {
      m_threads.push_back(std::jthread(&Computer<T>::routine, &(m_computers[i])));
      m_computers[i].set_stop_source(m_threads[i].get_stop_source());

      // probably not necessary
      while (!m_threads[i].joinable())
	std::this_thread::yield();
    }

  if (debug::EXECUTIVE) std::osyncstream(std::cout) << "done.\n";
    
  // a lot for a computer
  std::this_thread::sleep_for(std::chrono::milliseconds(1));
}

// * Manager private methods implementation

template<std::floating_point T>
void Manager<T>::reset_range()
{
  m_context_ptr->InitializeRange();

  if (debug::EXECUTIVE) std::println("Range reset.");
}
  
template<std::floating_point T>
void Manager<T>::reread_functor()
{
  if (debug::SEMIFREQUENT) std::println("Rereading functor.");

  for (std::size_t i {0}; i < Manager<T>::THREADS; ++i)
    m_computers[i].set_map(m_context_ptr->GetUpdatedMap());
}

template<std::floating_point T>
void Manager<T>::update_all()
{
  reread_functor(); // Map per computer

  UpdateMapParameters();
    
  resample_domain(); // Reread (resample all) domain 
  reset_range();     // Set range corresponding to domain
    
  if (debug::EXECUTIVE)
    std::println("{} computers and {} threads. {} parts.", m_computers.size(),
		 m_threads.size(), Manager<T>::SUBDOMAINS);
}
  
template<std::floating_point T>
void Manager<T>::setup_computers()
{
  if (debug::EXECUTIVE) std::println("Computers setup. {}", Manager<T>::THREADS);

  m_computers.clear();
    
  for (std::size_t t_index {0}; t_index < Manager<T>::THREADS; ++t_index)
    {
      Functor<T> map { m_context_ptr->GetUpdatedMap() };

      s_ptr<range_t<T>> range_ptr { m_context_ptr->GetRangePtr() };
	
      Computer<T> computer{t_index, map, range_ptr};

      m_computers.push_back(std::move(computer));
    }
    
  if (debug::EXECUTIVE)
    std::print("Done setting up {} unitialized computers.\n", m_computers.size());

  // Threads per computer (not threads yet). Constructor used is unspecified.
  m_threads = std::vector<std::jthread>(Manager<T>::THREADS);    

  if (debug::EXECUTIVE)
    std::println("{} empty threads corresponding to computers.", m_threads.size());
}

template<std::floating_point T>
void Manager<T>::release_waiting()
{
  if (debug::FREQUENT) std::osyncstream(std::cout) << "Manager releases waiting barrier.\n";

  Manager<T>::computing.reset();
      
  for (std::size_t i {0}; i < Manager<T>::THREADS; ++i)
    Manager<T>::waiting_sem.release();
}

template<std::floating_point T>
void Manager<T>::await_done()
{
  if (debug::FREQUENT) std::osyncstream(std::cout) << "Waiting for all ... ";

  do
    {
      std::this_thread::yield();
    }
  while (Manager<T>::computing.get() < Manager<T>::THREADS);
    
  if (debug::FREQUENT) std::osyncstream(std::cout) << "all done.\n";    
}

template<std::floating_point T>
void Manager<T>::release_done()
{
  if (debug::FREQUENT) std::osyncstream(std::cout) << "Manager releases done barrier.\n";
    
  Manager<T>::computing.reset();
    
  for (std::size_t i {0}; i < Manager<T>::THREADS; ++i)
    Manager<T>::done_sem.release();
}

template<std::floating_point T>
void Manager<T>::acquire_all()
{
  for (int i {0}; i < debug::SEMAPHORE; ++i)
    {
      Manager<T>::waiting_sem.acquire();
      Manager<T>::done_sem.acquire();      
    }
    
  if (debug::EXECUTIVE) std::osyncstream(std::cout) << "Manager acquired all of both semaphores.\n";
}

