export module model:sets;
import :types;
import :statics_model;

import std;

/**
   Abstract classes AbstractCurve and ConvexSet
 */
export {
    
  template<std::floating_point T> class AbstractCurve
  {
  public:
    
    AbstractCurve()
    {
      if (debug::CONSTRUCTION) std::println("AbstractCurve default constructor");
    }

    AbstractCurve(const curve_t<T>& curve, const struct_t<T>& params_ref) : m_curve {curve}
    {
      *m_params_ptr = params_ref;
      
      if (debug::CONSTRUCTION) std::println("AbstractCurve two-parameter constructor.");
    }

    ~AbstractCurve() = default;
    AbstractCurve(const AbstractCurve<T>& copied) = default;
    AbstractCurve<T>& operator=(const AbstractCurve<T>& copied) = default;
    AbstractCurve(AbstractCurve<T>&& moved) noexcept = default;
    AbstractCurve<T>& operator=(AbstractCurve<T>&& moved) = default;

    const std::string Name() const { return m_name; }
    long Id() const { return m_id; }

    // void SetChanged() {
    //   m_changed.test_and_set(std::memory_order_acquire);
    // }
    
    void SetResolution(unsigned r) { m_resolution = r; }
    unsigned GetResolution() const { return m_resolution; }
    
    // modifies this when handing out shared pointer
    s_ptr<params_t<T>> const GetParametersPtr() const { return m_params_ptr->get_ptr(); } 
    
    friend const std::string to_string<>(const AbstractCurve<T>& curve);
    
  protected:
    // std::atomic_flag m_changed;
    
    std::string m_name;
    long m_id;
    
    unsigned m_resolution { 0 };
    curve_t<T> m_curve { nullptr }; 
    s_ptr<params_t<T>> m_params_ptr { params_t<T>::create() };

    cplx_t<T> const value(const T t) const { return this->m_curve(t, m_params_ptr->m_values); }
    const path_t<T> samples(unsigned resolution) const;
  };
  
  template<std::floating_point T> class ConvexSet : public AbstractCurve<T>
  {
  public:

    static inline ConvexSet<T> DefaultSet { ConvexSet<T>() };
    
    ConvexSet()
    {
      m_name = "Default set";
      m_id = 99999;
      m_params_ptr->m_values = params_t<T>::ZERO;
      m_curve = [] (const T t, const struct_t<T>& params) { return 0; };
    }

    ConvexSet(ConvexSet<T>&& moved) noexcept
    {
      m_id = moved.m_id;
      m_name = moved.m_name;
      m_resolution = moved.m_resolution;
      m_curve = moved.m_curve;
      m_params_ptr->m_values = moved.m_params_ptr->m_values;

      //moved.m_curve = nullptr;
      //moved.m_params_ptr = nullptr;      
    }
    
    ConvexSet<T>& operator=(ConvexSet<T>&& moved)
    {
      m_id = moved.m_id;
      m_name = moved.m_name;
      m_resolution = moved.m_resolution;
      m_curve = moved.m_curve;
      m_params_ptr->m_values = moved.m_params_ptr->m_values;
      
      //moved.m_curve = nullptr;
      //moved.m_params_ptr = nullptr;

      return *this;
    }

    static ConvexSet<T> copy(const ConvexSet<T>& copied)
    {
      static ConvexSet<T> set{};

      set.m_name = copied.m_name;
      set.m_id = copied.m_id;
      
      set.m_params_ptr->m_values = copied.m_params_ptr->m_values;
      set.m_curve = copied.m_curve;

      return std::move(set);
    }

    /* Since we are templates inheritance must be respecified - in every extending class */
    
    using AbstractCurve<T>::AbstractCurve;
    
    using AbstractCurve<T>::Name;
    using AbstractCurve<T>::Id;
    
    using AbstractCurve<T>::SetResolution;
    using AbstractCurve<T>::GetResolution;
    using AbstractCurve<T>::GetParametersPtr;
    
    const path_t<T> boundary() const;

    /**
       The heavy burden of the application is carried out in this method. Consider where to
       locate it. Perhaps locate it properly and return pointers instead.
       Therefore, since it's parameter space is tiny in comparison to domain data generated
       here, the parameters can be kept in each object and be exposed with a pointer.
       Functor parameters is copied into the object by value when updated.
    */
    const set_t<T> homotopic_representation(const std::size_t parts) const;

    /**
       Variant used only in to_string to make small representations
     */
    const set_t<T> homotopic_representation(const std::size_t parts, const unsigned resolution) const;

    friend const std::string to_string<>(const ConvexSet<T>& set);
    
  protected:
    //using AbstractCurve<T>::m_changed;
    
    using AbstractCurve<T>::m_name;
    using AbstractCurve<T>::m_id;

    using AbstractCurve<T>::m_resolution;  // since we are templates inheritance must be respecified
    using AbstractCurve<T>::m_curve;  
    using AbstractCurve<T>::m_params_ptr;

    using AbstractCurve<T>::value;
    using AbstractCurve<T>::samples;
  };
}

/**
   Concrete classes Line, Rectangle and Ellipse
*/
export {
  
  template<std::floating_point T> class Line : public AbstractCurve<T>
  {
  public:
    
    //using AbstractCurve<T>::AbstractCurve;

    Line(const cplx_t<T>& start, const cplx_t<T>&);

    using AbstractCurve<T>::Name;
    using AbstractCurve<T>::Id;
    
    using AbstractCurve<T>::SetResolution;
    using AbstractCurve<T>::GetResolution;
    using AbstractCurve<T>::GetParametersPtr;
    
  protected:
    //using AbstractCurve<T>::m_changed;
    using AbstractCurve<T>::m_name;
    using AbstractCurve<T>::m_id;
    
    using AbstractCurve<T>::m_resolution;  
    using AbstractCurve<T>::m_curve;
    using AbstractCurve<T>::m_params_ptr;

    using AbstractCurve<T>::value;
    using AbstractCurve<T>::samples;
  };

  template<std::floating_point T> class Rectangle : public ConvexSet<T>
  {
  public:

    static inline ConvexSet<T> Example { Rectangle(cplx_t<T>(-1.0,-1.0), cplx_t<T>(1.0, -1.0), 2.0, true, "Rectangle") };

    // using ConvexSet<T>::ConvexSet;
    
    Rectangle(const cplx_t<T>& start, const cplx_t<T>& end, const T height, const bool orientation, const std::string& name);

    Rectangle(Rectangle<T>&& moved) noexcept
    {
      m_id = moved.m_id;
      m_name = moved.m_name;
      m_resolution = moved.m_resolution;
      m_curve = moved.m_curve;
      m_params_ptr->m_values = moved.m_params_ptr->m_values;

      //moved.m_curve = nullptr;
      //moved.m_params_ptr = nullptr;      
    }
    
    Rectangle<T>& operator=(Rectangle<T>&& moved)
    {
      m_id = moved.m_id;
      m_name = moved.m_name;
      m_resolution = moved.m_resolution;
      m_curve = moved.m_curve;
      m_params_ptr->m_values = moved.m_params_ptr->m_values;
      
      //moved.m_curve = nullptr;
      //moved.m_params_ptr = nullptr;

      return *this;
    }
    
    using ConvexSet<T>::Name;
    using ConvexSet<T>::Id;
    
    using ConvexSet<T>::SetResolution;
    using ConvexSet<T>::GetResolution;
    using ConvexSet<T>::GetParametersPtr;
    
    using ConvexSet<T>::boundary;
    using ConvexSet<T>::homotopic_representation;

    const path_t<T> Corners() const;

  protected:
    //using ConvexSet<T>::m_changed;
    using ConvexSet<T>::m_name;
    using ConvexSet<T>::m_id;

    using ConvexSet<T>::m_resolution;  // since we are templates inheritance must be respecified    
    using ConvexSet<T>::m_curve;  
    using ConvexSet<T>::m_params_ptr;

    using ConvexSet<T>::value;
    using ConvexSet<T>::samples;
  };

  template<std::floating_point T> class Ellipse : public ConvexSet<T>
  {
  public:

    static inline Ellipse<T> Example { Ellipse(cplx_t<T>(0.0, 0.0), cplx_t<T>(1.0, 0.0), static_cast<T>(1.0), "Ellipse") };
    
    // using ConvexSet<T>::ConvexSet;
    
    Ellipse(const cplx_t<T>& centre, const cplx_t<T>& horisontal, T height, const std::string& name);

    using ConvexSet<T>::Name;
    using ConvexSet<T>::Id;
    
    using ConvexSet<T>::SetResolution;
    using ConvexSet<T>::GetResolution;
    using ConvexSet<T>::GetParametersPtr;
    
    using ConvexSet<T>::boundary;
    using ConvexSet<T>::homotopic_representation;

    const cplx_t<T> centre() const;

  protected:
    //using ConvexSet<T>::m_changed;
    using ConvexSet<T>::m_name;
    using ConvexSet<T>::m_id;

    using ConvexSet<T>::m_resolution;  // since we are templates inheritance must be respecified
    using ConvexSet<T>::m_curve;     
    using ConvexSet<T>::m_params_ptr;

    using ConvexSet<T>::value;
    using ConvexSet<T>::samples;
  };
}

// * Implementations

/*** AbstractCurve *************************************************************
*/

template<std::floating_point T>
const path_t<T> AbstractCurve<T>::samples(unsigned resolution) const
{
  path_t<T> subset;
  
  T dt { static_cast<T>(1.0) / (resolution-1) };
  T t {0.0};

  cplx_t<T> z {0.0, 0.0};;

  if (m_curve)
    {
      for (unsigned i = 0; i < resolution; i++)
	{
	  z = m_curve(t, m_params_ptr->m_values);
	  subset.push_back(z);
	  t += dt;
	}
    }
  
  return subset;
}

/*** Line class ***************************************************************
*/

template<std::floating_point T>
Line<T>::Line(const cplx_t<T>& start, const cplx_t<T>& end) : AbstractCurve<T>()
{
  m_params_ptr->m_values.a = start;
  m_params_ptr->m_values.b = end - start;
  
  m_curve = [] (const T t, const struct_t<T>& params) { return params.a + t*params.b; };

  if (debug::CONSTRUCTION)
    std::println("Line constructor.");
};

/*** ConvexSet *****************************************************************
*/

template<std::floating_point T>
const path_t<T> ConvexSet<T>::boundary() const
{
  // paths are assumed to be closed, first and last same
  const path_t<T> bdry { this->samples(m_resolution) }; 

  if (debug::EXECUTIVE)
    std::println("Rendered {} size boundary.", bdry.size());

  return bdry;
}

template<std::floating_point T>
const set_t<T> ConvexSet<T>::homotopic_representation(const std::size_t parts) const
{
  path_t<T> bdry(m_resolution-1, 0.0);
  set_t<T> homotopic(parts, path_t<T>(m_resolution-1, 0.0));

  bdry = this->boundary();
  
  if (debug::EXECUTIVE)
    std::println("Rendering {}x{} homotopic representation from {} size boundary. Resolution {}.",
		 homotopic.size(), homotopic[0].size(), bdry.size(), m_resolution);
  
  const cplx_t<T> center = average<T>(bdry);

  translate(bdry, -center);

  T dr { static_cast<T>(1.0) / (parts-1) };
  T r {1.0};
  
  for (std::size_t j {0}; j < parts; ++j)
  {
    
    path_t<T> path(m_resolution-1, 0.0);
    homotopic[j] = path;

    // skipped last element is same as first since homotopic curves are closed
    for (std::size_t i {0}; i < m_resolution-1; ++i)
      {
	homotopic[j][i] = r * bdry[i];
      }      
    r -= dr;
  }

  for (std::size_t j {0}; j < parts ; j++)
    translate(homotopic[j], center);

  return homotopic;
}

template<std::floating_point T>
const set_t<T> ConvexSet<T>::homotopic_representation(const std::size_t parts, const unsigned resolution) const
{
  path_t<T> bdry(resolution-1, 0.0);
  set_t<T> homotopic(parts, path_t<T>(resolution-1, 0.0));

  bdry = this->samples(resolution);
  
  if (debug::EXECUTIVE)
    std::println("Rendering {}x{} homotopic representation from {} size boundary. Resolution {}.",
		 homotopic.size(), homotopic[0].size(), bdry.size(), resolution);
  
  const cplx_t<T> center = average<T>(bdry);

  translate(bdry, -center);

  T dr { static_cast<T>(1.0) / (parts-1) };
  T r {1.0};
  
  for (std::size_t j {0}; j < parts; ++j)
  {
    
    path_t<T> path(resolution-1, 0.0);
    homotopic[j] = path;

    // skipped last element is same as first since homotopic curves are closed
    for (std::size_t i {0}; i < resolution-1; ++i)
      {
	homotopic[j][i] = r * bdry[i];
      }      
    r -= dr;
  }

  for (std::size_t j {0}; j < parts ; j++)
    translate(homotopic[j], center);

  return homotopic;
}

/*** Rectangle *****************************************************************
*/

template<std::floating_point T>
Rectangle<T>::Rectangle(const cplx_t<T>& start, const cplx_t<T>& end,
			const T height, const bool orientation, const std::string& name) : ConvexSet<T>{}
{
  m_name = name;
  m_id = static_cast<long>(std::accumulate(m_name.begin(), m_name.end(), 0) + m_name[0]*10000);
			 
  cplx_t<T> du {end - start};
  cplx_t<T> dv {du};

  // orthogonal 
  dv = orientation ? (cplx_t<T> {0.0,1.0} * dv) : (cplx_t<T> {0.0,-1.0} * dv); 
  // length 1 
  dv *= 1.0 / std::abs(dv);
  dv *= height; 

  m_params_ptr->m_values.a = start;
  m_params_ptr->m_values.b = du;
  m_params_ptr->m_values.c = dv;

  // the parameter point in [0,0.5] where dv vector is in effect
  m_params_ptr->m_values.K = 0.5 * (std::abs(du) / (std::abs(du) + std::abs(dv)));

  // the parameter point in [0.5,1] where -dv vector is in effect
  m_params_ptr->m_values.L = m_params_ptr->m_values.K + 0.5;
  
  m_curve = [] (const T t, const struct_t<T>& params) {
    
    T t1 { params.K }; // t for first corner
    T t3 { params.L }; // t for third corner
    
    // along base vector
    if (t >= 0 && t < t1)
      return params.a + static_cast<T>(((t-0.0) / (t1-0.0)))*params.b;
    // along side vector
    if (t >= t1 && t < 0.5)
      return params.a + params.b + static_cast<T>(((t-t1) / (0.5-t1)))*params.c;
    // along backwards base vector
    if (t >= 0.5 && t < t3)
      return params.a + params.c + static_cast<T>((1.0 - (t-0.5) / (t3-0.5)))*params.b;
    // last backward side vector, back to start 
    if (t >= t3 && t < 1)
      return params.a + static_cast<T>((1.0 - (t-t3) / (1.0-t3)))*params.c;
      
    // should not be reached (start point)
    return params.a;
  };
};

template<std::floating_point T>
const path_t<T> Rectangle<T>::Corners() const
{
  static path_t<T> corners(4);

  cplx_t<T> A = m_params_ptr->m_values.a;
  cplx_t<T> B = m_params_ptr->m_values.b;
  cplx_t<T> C = m_params_ptr->m_values.c;
    
  corners[0] = A;
  corners[1] = corners[0] + B;
  corners[2] = corners[1] + C;
  corners[3] = corners[2] - B;

  return corners;
}

/*** Ellipse *******************************************************************
*/

template<std::floating_point T>
Ellipse<T>::Ellipse(const cplx_t<T>& center,
		    const cplx_t<T>& horisontal, T height, const std::string& name)
  : ConvexSet<T>{}
{
  m_name = name;
  m_id = static_cast<long>(std::accumulate(m_name.begin(), m_name.end(), 0) + m_name[0]*10000);
  
  m_params_ptr->m_values.a = center;
  m_params_ptr->m_values.b = horisontal;
  
  m_params_ptr->m_values.c = height * (static_cast<T>(1.0) / std::abs(horisontal)) * (cplx_t<T>{0.0,1.0} * horisontal);
  
  m_curve = [] (const T t, const struct_t<T>& params) {    

    cplx_t<T> u = static_cast<T>(std::cos(t*2*std::numbers::pi))*(params.b);
    cplx_t<T> v = static_cast<T>(std::sin(t*2*std::numbers::pi))*(params.c);

    return params.a + u + v;
  };
};

