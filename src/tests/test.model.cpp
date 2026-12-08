import model;
import control;

import std;

using namespace std::complex_literals;


const struct_t<double> example_struct()
{
  static struct_t<double> t1;
  
  t1.a = 1.0 + 1.0i; t1.b = 2.0 + 2.0i;  t1.c = 3.0 + 3.0i; t1.d = 4.0 + 4.0i;
  t1.K = 9.8;  t1.L = 8.7;  t1.M = 7.6;  t1.N = 6.5;

  return t1;
}


static const struct_t<double> struct_function(const struct_t<double>& s)
{
  struct_t<double> s0 { s };

  s0.a = 2.0*s0.a;
  s0.b = 2.0*s0.b;
  s0.c = 2.0*s0.c;

  return s0;
}

static const path_t<double> vector_function(const path_t<double>& path)
{
  path_t<double> path0 { path };

  for (auto& z : path0)
    z *= 2.0;

  return path0;
}

static const Line<double> set_function(const Line<double>& line)
{
  static Line<double> line0 { line };
  
  s_ptr<params_t<double>> prms0_ptr { line0.GetParametersPtr() };

  prms0_ptr->m_values.a = - 1.0;
  prms0_ptr->m_values.b = - 1.0;
  prms0_ptr->m_values.c = - 1.0;

  return line0;
}


void test_structs()
{
  struct_t<double> t1;

  t1.a = 1.0 + 1.0i;
  t1.b = 2.0 + 2.0i;
  t1.c = 3.0 + 3.0i;
  t1.d = 4.0 + 4.0i;
  t1.K = 9.8;
  t1.L = 8.7;
  t1.M = 7.6;
  t1.N = 6.5;

  struct_t<double> t2 {t1};
  struct_t<double> t3;

  t3 = t2;
  t2 = t3;

  struct_t<double> t4 = struct_function(t3);
  
  std::println("Copied parameter structs:\n {} {} {}", to_string(t1), to_string(t2), to_string(t3));
  std::println("Passed into functions struct:\n {}", to_string(t4));

  std::print("------------------------ structs test done --------------------\n");
}

void test_instances()
{
  const cplx_t<float> zero(0.0, 0.0);
  
  ConvexSet<float> rectangle { std::move(Rectangle<float>::Example) };
  ConvexSet<float> ellipse { std::move(Ellipse<float>::Example) };

  ConvexSet<float> rectangle_copy = ConvexSet<float>::copy(rectangle);
  
  Quadratic<float> quad( {zero, zero, zero },"Zero quadratic");
  Functor<float> translation { std::move(Quadratic<float>::TranslationExample) };

  std::println("{}", to_string(rectangle));
  std::println("Copied:\n{}", to_string(rectangle_copy));
  std::println("{}", to_string(ellipse));

  std::println("{}", to_string(quad));
  std::println("{}", to_string(translation));

  ConvexSet<float> moved_rect = std::move(rectangle);
  ConvexSet<float> moved_elli = std::move(ellipse);
  
  struct_t<float>* rect_val_ptr = &(moved_rect.GetParametersPtr()->m_values);
  struct_t<float>* elli_val_ptr = &(moved_elli.GetParametersPtr()->m_values);
  
  rect_val_ptr->a = cplx_t<float>(-1.0, 0.0);
  elli_val_ptr->a = cplx_t<float>(-1.0, 0.0);

  struct_t<float>* rect_copy_val_ptr = &(rectangle_copy.GetParametersPtr()->m_values);
  rect_copy_val_ptr->a = cplx_t<float>(-10.0, 10.0);
  std::println("Copied, changed parameters: \n{}", to_string(rectangle_copy));
  
  Quadratic<float> moved_quad { std::move(quad) };
  Functor<float> moved_translation { std::move(translation) };

  struct_t<float> quad_val = moved_quad.GetParameters();
  quad_val.a = cplx_t<float>(-3.0, 3.0);
  moved_quad.WriteParameters(quad_val);

  struct_t<float> translation_val = moved_translation.GetParameters();
  translation_val.a = cplx_t<float>(-1.0, 2.1);
  moved_translation.WriteParameters(translation_val);

  std::println("Moved, with parameter change:\n{}", to_string(moved_rect));
  std::println("Moved, with parameter change:\n{}", to_string(moved_elli));
  
  std::println("Moved, with parameter change:\n{}", to_string(moved_quad));
  std::println("Moved, with parameter change:\n{}", to_string(moved_translation));

  Functor<float> moved_moved_translation { std::move(moved_translation) };
  std::println("Moved moved:\n{}", to_string(moved_moved_translation));

  std::println("------------------------ instances test done --------------------\n");
}

void test_sets()
{
  Line<double> L1{-1.0+2.0i, 1.0-2.0i};

   std::println("{}", to_string(L1));

   const cplx_t<double> a2 {-1.0, 0.0};
   const cplx_t<double> b2 {1.0, 0.0};
   double h2 {2.0};

   Rectangle<double> R1{a2,b2,h2,true, "Rectangle R1" };

   std::println("Rectangle R1 parameters\n {}", to_string(*(R1.GetParametersPtr())));
   R1.SetResolution(16);
   
   path_t<double> b = R1.boundary();
   std::println("Rectangle R1 boundary with resolution 16 {}", to_string(b));

   R1.SetResolution(2048);
   b = R1.boundary();
   std::println("Boundary with resolution 2048 {}", to_string(b));

   R1.SetResolution(6);
   set_t<double> s = R1.homotopic_representation(4);
   std::println("Rectangle at 4x6 points {}", to_string(s));
   
   std::print("------------------------ sets test done --------------------\n");
}

void test_functions()
{
  std::vector<cplx_t<double>> coefs {0.0, 0.0, 1.0};

  Quadratic<double> polynomial{coefs, "Quadratic Q1" };
  
  std::println("Quadratic polynomial z^2 \n{}", to_string(polynomial));

  std::println("f(1)={}, f(-1)={} f(i)={}\n",
	       to_string(polynomial(1.0)), to_string(polynomial(-1.0)), to_string(polynomial(1.0i)));

  Quadratic<double> p_copy { polynomial };

  std::println("Copied polynomial\n{}", to_string(p_copy));

  std::println("f_copy(1)={}, f_copy(-1)={} f_copy(i)={}\n",
	       to_string(p_copy(1.0)), to_string(p_copy(-1.0)), to_string(p_copy(1.0i)));

  struct_t<double> t1 = example_struct();
  
  p_copy.WriteParameters(t1);
  p_copy(0.0);
  
  std::println("Copied polynomial with changed parameters\n{}", to_string(p_copy));
  std::println("Quadratic polynomial z^2\n{}", to_string(polynomial));

  set_t<double> domain_0 = {{2.0, 1.0}, {1.0i, 2.0i}};
  set_t<double> range_0 = set_t<double>(2, path_t<double>(2, 0.0));

  for (int i {0}; i < 2; ++i)
    for (int j {0}; j < 2; ++j)
      range_0[i][j] = p_copy(domain_0[i][j]);

  std::println("Domain {} gives range {} under {}", to_string(domain_0), to_string(range_0), p_copy.Name());

  std::println("------------------------ functions test done --------------------\n");
}

void test_model()
{
  const cplx_t<double> a3 {-1.0, 0.0};
  const cplx_t<double> b3 {1.0, 0.0};
  double h3 {2.0};
  
  Rectangle<double> rectangle{a3, b3, h3, true, "Rectangle R2"};
   
  std::vector<cplx_t<double>> coefs {1.0, 0.0, 1.0};

  Quadratic<double> quadratic{coefs, "Quadratic Q2"};
  
  rectangle.SetResolution(8);
  
  s_ptr<Context<double>> context_ptr { std::make_shared<Context<double>>(quadratic, rectangle) };

  std::println("{}", to_string(*context_ptr));

  std::println("Rectangle boundary {}", to_string(context_ptr->m_domain_ptr->boundary()));

  context_ptr->SetResolution(8);
  context_ptr->InitializeRange();

  s_ptr<range_t<double>> range_ptr = context_ptr->GetRangePtr();
  
  range_t<double> range = *range_ptr;

  set_t<double> domain {context_ptr->m_domain_ptr->homotopic_representation(4) };
  
  std::println("Context range (size: {}x{}) {}", range.m_range.size(),
	       (range.m_range)[0].size(), to_string(range.m_range));

  std::println("Applying map to domain {}", to_string(domain));

  Functor<double> map = context_ptr->GetUpdatedMap();
  
  std::println("Fresh map from context:\n{}", to_string(map));
  
  for (unsigned i {0}; i < domain.size(); ++i)
    for (unsigned j {0}; j < domain[0].size(); ++j)
      range.m_range[i][j] = map(domain[i][j]);
  
  std::println("New range with map: {}", to_string(range.m_range));

  s_ptr<params_t<double>> dom_prms_ptr { context_ptr->GetDomainParametersPtr() };
  s_ptr<params_t<double>> map_prms_ptr { context_ptr->GetMapParametersPtr() };

  map_prms_ptr->m_values = struct_t<double>{9.0, 4.0, 0.0, 0.0, 0.0, 0.0, 0.0, 999.0}; 
  std::println("Changed map parameters outside context:\n{}", to_string(*map_prms_ptr));
  std::println("{}", to_string(*context_ptr));


  Functor<double> map_1 = context_ptr->GetUpdatedMap();
  std::println("Fetched updated map {}", to_string(map_1));
  
  for (unsigned i {0}; i < domain.size(); ++i)
    for (unsigned j {0}; j < domain[0].size(); ++j)
      range.m_range[i][j] = map_1(domain[i][j]);

  std::println("Range: {}", to_string(range.m_range));

  Context<double> double_context_df;

  std::println("Default double context:\n {}", to_string(double_context_df));

  double_context_df.WriteDomain(rectangle);
  double_context_df.WriteMapAndParameters(quadratic);
  
  s_ptr<range_t<double>> range_df = double_context_df.GetRangePtr();
  s_ptr<params_t<double>> domain_prms_df = double_context_df.GetDomainParametersPtr();
  s_ptr<params_t<double>> map_prms_df = double_context_df.GetMapParametersPtr(); 

  std::println("Default context written to (domain R2 and map Q2).");
  std::println("{}", to_string(*domain_prms_df));
  std::println("{}", to_string(*map_prms_df));

  Functor<double> f_default = double_context_df.GetUpdatedMap();
  std::println("{}", to_string(f_default));

  std::println("{}", to_string(*(double_context_df.m_domain_ptr)));
  
  std::println("------------------------ model test done --------------------\n");
}


int main()
{
  std::print("----------------------- model module test -------------------\n");

  test_structs();
  test_instances();
  test_sets();
  test_functions();
  test_model();
  
  std::print("----------------------- module test done -------------------\n");
  
  return 0;
}

