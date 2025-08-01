#ifndef PS_CORE_SYS_TYPEDEF_HH
#define PS_CORE_SYS_TYPEDEF_HH

namespace Ps {
  typedef float Float;

  /* Float version to avoid double promotion */
  constexpr Float PI  = 3.14159265358979323846f;
  constexpr Float TAU = 2.0 * PI;
}


#endif
