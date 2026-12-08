import model;
import control;

import std;

ConvexSet<double> domain;
Functor<double> map;

s_ptr<Manager<double>> manager_ptr;
s_ptr<Context<double>> context_ptr;

s_ptr<params_t<double>> domain_prms_ptr;
s_ptr<params_t<double>> map_prms_ptr;

unsigned long iterations, resolution, subdomains, points;


void report_iterations()
{
  iterations = Manager<double>::iterations.get();
  resolution = context_ptr->m_domain_ptr->GetResolution();
  subdomains = Manager<double>::SUBDOMAINS;
  points = iterations*resolution*subdomains;

  std::println("iterations: {} resolution: {} subdomains: {} points: {}\n",
	       iterations, resolution, subdomains, points);
}

void setup_test()
{
  std::print("----------------------------- setup test -----------------------------\n\n");
  
  domain = Rectangle<double>{1.0, 2.0, 2, true, "R1"};  
  
  std::vector<cplx_t<double>> coefs {1.0, 0.0, 1.0};
  
  map = Quadratic<double>{coefs, "Q1"};
  
  context_ptr = std::make_shared<Context<double>>(map, domain); 
  manager_ptr = std::make_shared<Manager<double>>(context_ptr);

  std::print("----------------------------- setup test done ------------------------\n\n");
}

void iterate_many()
{
  std::print("------------------------ iterating -----------------------------------\n\n");
    
  set_t<double> range = context_ptr->GetRangePtr()->m_range;
  
  std::println("Range (size: {}x{}) {}Applying f to domain.",
	       range.size(), range[1].size(), to_string(range));
  
  for (int j {0}; j < 5; j++)
    for (int i {0}; i < 1'000; ++i)
      (*manager_ptr).Iterate();

  report_iterations();
}

void iterate_params()
{
  std::print("------------- iterating with parameter change ------------------------\n\n");
  
  double dt = 0.5;
  
  struct_t<double> params = (context_ptr->GetMapParametersPtr())->m_values;
  
  for (int j {0}; j < 5; j++)
    {
      for (int i {0}; i < 1'000; ++i)
	(*manager_ptr).Iterate();
      
      params.a += dt;
      manager_ptr->WriteMapParameters(params);
    }
  
  report_iterations();
}

void configure_test_1()
{
  std::print("------------------------ reconfigure test 1 --------------------------\n\n");
    
  context_ptr->SetResolution(1'000);
  manager_ptr->ReconfigureThreading(8);
  manager_ptr->ReconfigureSubdomains(14);

  std::print("------------------------ reconfigure test 1 done ---------------------\n\n");
}

void configure_test_2()
{
  std::print("------------------------ reconfigure test 2 --------------------------\n\n");
  
  context_ptr->SetResolution(500);
  manager_ptr->ReconfigureSubdomains(20);
  manager_ptr->ReconfigureThreading(6);

  std::print("------------------------ reconfigure test 2 done ---------------------\n\n");
}

void default_test()
{
  std::print("------------------------ default setup test --------------------------\n\n");
  manager_ptr = std::make_shared<Manager<double>>();
  context_ptr = manager_ptr->GetContext();

  domain = std::move(*(context_ptr->m_domain_ptr));
  map = context_ptr->GetUpdatedMap();
  
  domain_prms_ptr = manager_ptr->GetDomainParametersPtr();
  map_prms_ptr = manager_ptr->GetMapParametersPtr();

  //static_assert(*domain_prms_ptr == *(context_ptr->GetDomainParametersPtr()));
  //static_assert(*map_prms_ptr == *(context_ptr->GetMapParametersPtr()));

  std::println("domain\n{}", to_string(domain_prms_ptr->m_values));
  std::println("map\n{}", to_string(map_prms_ptr->m_values));  
  std::println("From ConvexSet:\n{}", to_string(domain.GetParametersPtr()->m_values));
  std::println("From Functor:\n{}", to_string(map.GetParameters()));
    
  domain_prms_ptr->m_values.a = cplx_t<double>(-99.0, 33.0);
  map_prms_ptr->m_values.a = cplx_t<double>(-128.0, 256.0);

  std::println("Updated params in domain and map\n");
  std::println("domain\n{}", to_string(domain_prms_ptr->m_values));
  std::println("map\n{}", to_string(map_prms_ptr->m_values));  
  domain = std::move(*(context_ptr->m_domain_ptr));
  map = context_ptr->GetUpdatedMap();
  std::println("From ConvexSet:\n{}", to_string(domain.GetParametersPtr()->m_values));
  std::println("From Functor:\n{}", to_string(map.GetParameters()));
    
  std::println("{}", to_string(*context_ptr));
     
  std::print("------------------------ default setup test done ---------------------\n\n");
}


int main()
{
  default_test();
  std::println("{}", to_string(*manager_ptr));    
  manager_ptr->DisplayRange();

  (*manager_ptr).Terminate();
  (*manager_ptr).Join();
  
  setup_test();
  iterate_many();
  std::println("{}", to_string(*manager_ptr));    
  manager_ptr->DisplayRange();

  iterate_params();
  std::println("{}", to_string(*manager_ptr));    
  manager_ptr->DisplayRange();

  configure_test_1();
  iterate_many();
  iterate_params();
  
  std::println("{}", to_string(*manager_ptr));    
  manager_ptr->DisplayRange();
  
  configure_test_2();
  iterate_many();
  iterate_params();
  
  std::println("{}", to_string(*manager_ptr));    
  manager_ptr->DisplayRange();

  (*manager_ptr).Terminate();
  (*manager_ptr).Join();

  std::print("------------------------ module control test done --------------------\n");
 }
