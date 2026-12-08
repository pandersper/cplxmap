export module model:statics_model;
import :types;

import std;

/** Point set manipulation and measurement
 */
export {
  
  template<std::floating_point T>
    const cplx_t<T> average(const path_t<T>& path)
  {
    cplx_t<T> a {0.0,0.0};

    for(std::size_t i = 0; i < path.size(); ++i) a += path[i];

    return (static_cast<T>(1.0 / path.size()))*a;
  }

  template<std::floating_point T>
    void translate(path_t<T>& path, const cplx_t<T>& origo)
  {
    for(std::size_t i = 0; i < path.size(); ++i) path[i] += origo;
  }

}
