export module model:functions;
import :types;
import :statics_model;

import std;

/** Abstract class Functor
 */
export template<std::floating_point T> class Functor
{
private:
  struct null_t{ explicit null_t() = default; };
  
public:
  
  static inline Functor<T> DefaultFunctor { Functor<T>(null_t()) };

  static Functor<T> copy(const Functor<T>& copied)
  {
    static Functor<T> functor{};
    
    functor.m_name = copied.m_name;
    functor.m_id = copied.m_id;    

    functor.m_parameters = copied.m_parameters;
    functor.m_procedure = copied.m_procedure;
    
    return functor;
  }
  
  Functor(null_t)
    : m_parameters {params_t<T>::ZERO},
      m_procedure { [] (const cplx_t<T>& z, struct_t<T> params) { return z; } }
  {
    m_name = "Default functor";
    m_id = 222222;
  };

  Functor() : Functor(null_t())
  {
    if (debug::CONSTRUCTION) std::println("Functor default constructor");
  }
 
  ~Functor()
  {
    if (debug::CONSTRUCTION) std::println("Functor default destructor");
  }
  
  Functor(const Functor<T>& copied) = default;
  Functor<T>& operator=(const Functor<T>& copied) = default;
  Functor(Functor<T>&& moved) = default;
  Functor<T>& operator=(Functor<T>&& moved) = default;

  cplx_t<T> operator()(const cplx_t<T>& z) const { return this->m_procedure(z, m_parameters); }

  long Id() const
  {
    return m_id;
  }

  const std::string Name() const
  {
    return m_name;
  }
  
  struct_t<T> GetParameters() const
  {
    return m_parameters;
  }

  void WriteParameters(const struct_t<T>& parameters)
  {
    m_parameters = parameters;
  }
  
  friend const std::string to_string<>(const Functor<T>& functor);
  
protected:
  long m_id;
  std::string m_name;
  
  struct_t<T> m_parameters;
  func_t<T> m_procedure;
};

/** Concrete classes Quadratic
 */
export template<std::floating_point T> class Quadratic : public Functor<T> 
{
public:
  
  static inline Functor<T> TranslationExample {
    std::move(Quadratic<T>({cplx_t<T>(0.5, 0.5), cplx_t<T>(0.0, 0.0), cplx_t<T>(0.0, 0.0)},
			   "Translation")) };
  static inline Functor<T> Example {
    std::move(Quadratic<T>({cplx_t<T>(1.0,0.0), cplx_t<T>(1.0, 0.0), cplx_t<T>(1.0, 0.0)},
			   "Quadratic")) };

  using Functor<T>::Functor;
  
  Quadratic(const std::vector<cplx_t<T>>& coefficients, const std::string& name);

  using Functor<T>::operator();

  using Functor<T>::Id;
  using Functor<T>::Name;
  using Functor<T>::WriteParameters;
  using Functor<T>::GetParameters;
  
protected:
  using Functor<T>::m_id;
  using Functor<T>::m_name;
  using Functor<T>::m_parameters;
  using Functor<T>::m_procedure;
};

// * Implementations

/** Quadratic */
template<std::floating_point T>
Quadratic<T>::Quadratic(const std::vector<cplx_t<T>>& coefficients, const std::string& name)
{
  m_name = name;
  m_id = static_cast<long>(std::accumulate(m_name.begin(), m_name.end(), 0)+m_name[0]*100000);
  
  m_parameters.a = coefficients[0];
  m_parameters.b = coefficients[1];
  m_parameters.c = coefficients[2];

  m_procedure = [](const cplx_t<T>& z, struct_t<T> params)
  {
    const cplx_t<T> u {params.a + (params.b)*z + (params.c)*z*z};
    
    return u;
  };
}  
