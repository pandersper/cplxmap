export module control:to_string;
import :computing;

import model;
import std;

export {

  template<std::floating_point T>
    const std::string to_string(const cplx_t<T>& z)
  {
    std::string str;
    
    if ( z.imag() < 0 )
      str = std::format("{:.1f}{:.1f}i", z.real(), z.imag());
    else
      str = std::format("{:.1f}+{:.1f}i", z.real(), z.imag());
    
    return std::format("{:^12}", str);
  }
  
  template<std::floating_point T>
    const std::string to_string(const struct_t<T>& params)
  {
    std::string str {"π: "};

    str += "{ ";
    str += std::format("\ta: {:^12} b: {:^12} c: {:^12} d: {:^12}\n",
		       to_string(params.a), to_string(params.b), to_string(params.c), to_string(params.d));
    str += std::format("\tK: {:^12.2} L: {:^12.2} M: {:^12.2} N: {:^12.2} ",
		       params.K, params.L, params.M, params.N);
    str += "}\n";
      
    return str;
  }

  template<std::floating_point T>
    const std::string to_string(const params_t<T>& params)
  {
    std::string str {"π: "};

    str += "{ ";
    str += std::format("\ta: {:^12} b: {:^12} c: {:^12} d: {:^12}\n",
		       to_string(params.m_values.a), to_string(params.m_values.b),
		       to_string(params.m_values.c), to_string(params.m_values.d));
    str += std::format("\tK: {:^12.2} L: {:^12.2} M: {:^12.2} N: {:^12.2} ",
		       params.m_values.K, params.m_values.L,
		       params.m_values.M, params.m_values.N);
    str += "}\n";
      
    return str;
  }
  
  const std::string to_string(map_t& map)
  {
    if (!debug::VECTORS) return "";
    
    std::string str {"α:\n"};
    
    for (auto& [domain, range] : map)
      str += "  " + std::to_string(domain) + " -> " + std::to_string(range) + "\n";
    
    return str;
  } 

  /** std::vector derivatives
   */
  
  template<std::floating_point T>
    const std::string to_string(const path_t<T>& path)
  {
    if (!debug::VECTORS) return "";
    
    std::string str {"γ: "};

    if (path.size() > 16)
      str += std::format("norm: {}", norm(path)) + "\n";
    else
      {
	str += "\n";
	
	for (auto& z : path)
	  str += to_string(z) + " ";

	str += "\n";
      }
    
    return str;
  }

  template<std::floating_point T>
    const std::string to_string(const set_t<T>& set)
  {
    if (!debug::VECTORS) return "";
    
    std::string str {"Ω={γ}: "};

    if (set.front().size() > 16)
      str += std::format("set_norm: {}", set_norm(set)) + "\n";
    else
      {
	str += "\n";	
	for (auto& path : set)
	  {
	    for (auto& z : path)
	      str += to_string(z) + " " ;
	    str += "\n";
	  }
      }
    
    return str;
  }
  
  /**  Model
       If these friends are put in their class files the compiler don't find them.
       Don't understand why though (built in intelligence?) but the templating
       moves instantiation accross files perhaps.
  */
  
  template<std::floating_point T>
    const std::string to_string(const AbstractCurve<T>& curve)
  {
    if (!debug::OBJECTS) return "";

    std::string str {"(γ): \n"};

    s_ptr<const params_t<T>> params_ptr = curve.GetParametersPtr(); 
    
    str += to_string(*params_ptr);
  
    return str;
  }

  template<std::floating_point T>
    const std::string to_string(const ConvexSet<T>& set)
  {
    if (!debug::OBJECTS) return "";

    std::string str { set.m_name + " (convex set " + std::to_string(set.m_id) + ")"};

    s_ptr<const params_t<T>> params_ptr = set.GetParametersPtr(); 
    
    str += " with parameters\n" + to_string(*params_ptr);

    if (debug::VECTORS)
      {
	const set_t<T> sampled = set.homotopic_representation(4,12);
	
	str += "\n4x12-representation:\n";
	
	str += to_string(sampled);
      }
	
    return str;
  }
    
  template<std::floating_point T>
    const std::string to_string(const Functor<T>& functor)
  {
    if (!debug::OBJECTS) return "";
    
    std::string str { functor.Name() + " (functor " + std::to_string(functor.m_id) + ")"};

    str += " with parameters\n" +  to_string(functor.m_parameters);

    return str;
  }

  template<std::floating_point T>
    const std::string to_string(const Context<T>& context)
  {
    if (!debug::OBJECTS) return "";

    std::string str {"\n\t--<Context>--\n"};

    str += to_string(context.m_map);
    str += to_string(*(context.m_domain_ptr));

    str +=
      "\t\tdomain pointer: " + std::format("{}", static_cast<void*>(context.m_domain_ptr.get())) +
      " (unique)" + "\n" +
      "\t\trange pointer:  " + std::format("{}", static_cast<void*>(context.m_range_ptr.get())) +
      " (use_count: " + std::to_string(context.m_range_ptr.use_count()) + ")\n";
    
    return str;
  }

  /** Control
   */
  
  template<std::floating_point T>	
    const std::string to_string(const Computer<T>& computer)
  {
    if (!debug::EXECUTIVE) return "";
    
    std::string str { std::format("Computer with id: {}\n", computer.m_id) };

    for (auto& subdomain : computer.m_subdomains)
      str += std::format("has subdomain with norm {}\n", norm(subdomain));

    return str;
  }
    
  template<std::floating_point T>	
    const std::string to_string(const Manager<T>& manager)
  {
    if (!debug::EXECUTIVE) return "";
      
    std::string str {"\n\t--<Manager>--\n"};

    str += "map parameters:\n" + to_string(*(manager.m_context_ptr->GetMapParametersPtr())) + "\n";
    str += "domain parameters:\n" + to_string(*(manager.m_context_ptr->GetDomainParametersPtr())) + "\n";

    for (std::size_t i {0}; i < Manager<T>::THREADS; ++i)
      {
	str += "tid: " + std::format("{}", manager.m_threads[i].get_id()) + "\t";

	if (i % 4 == 3)
	  str += "\n";
      }

    str += "\n";
    
    for (std::size_t i {0}; i < Manager<T>::THREADS; ++i)    
      str += to_string(manager.m_computers[i]);

    str += "\n";

    str += to_string(*(manager.m_context_ptr));

    return str;
  }
}
