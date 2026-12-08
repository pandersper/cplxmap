export module model:context;
export import :types;
export import :sets;
export import :functions;

import std;

/** The only class Context
 */
export {

  template<std::floating_point T> class Context
  {
  public:   
    
    u_ptr<ConvexSet<T>> const m_domain_ptr { std::make_unique<ConvexSet<T>>() };

    Context();
    Context(Functor<T> map, ConvexSet<T>& domain_ref);

    ~Context()
    {
      if (debug::CONSTRUCTION) std::println("Context destructor");
    }
    Context(const Context<T>& copied) = default; 
    Context<T>& operator=(const Context<T>& copied) = default; 
    Context(Context<T>&& moved) noexcept = default;
    Context<T>& operator=(Context<T>&& copied) = default;       

    void SetResolution(unsigned resolution);
    void WriteDomainParameters(struct_t<T>& params);
    set_t<T> ResampleDomain(std::size_t parts);
    void InitializeRange();
    
    Functor<T> GetUpdatedMap();
    
    s_ptr<params_t<T>> const WriteMapAndParameters(const Functor<T>& functor); 
    s_ptr<params_t<T>> const WriteDomain(ConvexSet<T>& domain);

    s_ptr<range_t<T>>  const GetRangePtr() const;
    s_ptr<params_t<T>> const GetDomainParametersPtr() const;
    s_ptr<params_t<T>> const GetMapParametersPtr() const;

    friend const std::string to_string<>(const Context<T>& context);
    
  private:
    std::size_t m_parts { debug::SUBDOMAINS };

    Functor<T> m_map { Functor<T>::DefaultFunctor };
    
    s_ptr<params_t<T>> m_map_params_ptr { params_t<T>::create() };    
    s_ptr<range_t<T>> m_range_ptr { range_t<T>::create() };
  };
}

// * Implementations

template<std::floating_point T>
Context<T>::Context(Functor<T> map, ConvexSet<T>& domain_ref)
  : m_map {map}    
{
  if (debug::EXECUTIVE) std::println("m_domain_ptr.get(): {}", static_cast<void*>(m_domain_ptr.get()));
  
  *m_domain_ptr = std::move(domain_ref);

  m_map_params_ptr->m_values = map.GetParameters();

  SetResolution(debug::RESOLUTION);
  InitializeRange();
}

template<std::floating_point T>
Context<T>::Context() 
{
  if (debug::EXECUTIVE)
    std::println("Default context: m_domain_ptr.get(): {}", static_cast<void*>(m_domain_ptr.get()));

  WriteDomain( ConvexSet<T>::DefaultSet );

  WriteMapAndParameters( Functor<T>::DefaultFunctor );   

  SetResolution( debug::RESOLUTION );

  InitializeRange();
}


template<std::floating_point T>
void Context<T>::SetResolution(unsigned resolution)
{
  m_domain_ptr->SetResolution(resolution);
  InitializeRange();

  if (debug::EXECUTIVE) std::println("Context changed resolution.");
}

template<std::floating_point T>
set_t<T> Context<T>::ResampleDomain(std::size_t parts)
{
  m_parts = parts;
  
  if (debug::EXECUTIVE) std::println("Context resamples {}x{} domain.", m_parts, m_domain_ptr->GetResolution());
  
  return m_domain_ptr->homotopic_representation(m_parts);
}

/** Range **/

template<std::floating_point T>
void Context<T>::InitializeRange()
{
  unsigned resolution = m_domain_ptr->GetResolution();

  m_range_ptr->m_range = set_t<T>(m_parts, path_t<T>(resolution-1, cplx_t<T>(0,0)));

  if (debug::EXECUTIVE) std::println("Range {}x{} initialized.", m_range_ptr->m_range.size(),
					 ((m_range_ptr->m_range)[0]).size());
}

template<std::floating_point T>
s_ptr<range_t<T>> const Context<T>::GetRangePtr() const
{
  return m_range_ptr->get_ptr();
}

/** Map **/

template<std::floating_point T>
Functor<T> Context<T>::GetUpdatedMap()
{
  m_map.WriteParameters(m_map_params_ptr->m_values);

  if (debug::SEMIFREQUENT) println("Updated map exported: {}", to_string(m_map));
  
  return m_map;
}

template<std::floating_point T>
s_ptr<params_t<T>> const Context<T>::WriteMapAndParameters(const Functor<T>& map)
{
  m_map = map;
  m_map_params_ptr->m_values = m_map.GetParameters();

  if (debug::SEMIFREQUENT) println("Wrote new functor with params: {}", to_string(m_map));
    
  return m_map_params_ptr->get_ptr();
}

template<std::floating_point T>
s_ptr<params_t<T>> const Context<T>::GetMapParametersPtr() const
{
  return m_map_params_ptr->get_ptr();
}

/** Domain **/

template<std::floating_point T>
void Context<T>::WriteDomainParameters(struct_t<T>& values)
{
  m_domain_ptr->GetParametersPtr()->m_values = values;
  m_domain_ptr->SetChanged();
}

template<std::floating_point T>
s_ptr<params_t<T>> const Context<T>::WriteDomain(ConvexSet<T>& domain)
{
  *m_domain_ptr = std::move(domain);

  if (debug::SEMIFREQUENT) println("Wrote new domain: {}", to_string(*m_domain_ptr));
  
  return m_domain_ptr->GetParametersPtr();
}

template<std::floating_point T>
s_ptr<params_t<T>> const Context<T>::GetDomainParametersPtr() const
{
  return m_domain_ptr->GetParametersPtr();
}
