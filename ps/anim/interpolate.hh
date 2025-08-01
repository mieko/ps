#ifndef PS_ANIM_INTERPOLATE_HH
#define PS_ANIM_INTERPOLATE_HH

#include <ps/geom/color.hh>
#include <ps/geom/size.hh>
#include <ps/geom/rect.hh>

namespace Ps {

  /* specialize this for your T's */

  template<typename T>
  inline T interpolate(const T& begin, const T& end, Float progress)
  {
    return begin + ((end - begin) * progress);
  }

  template<>
  inline Color interpolate(const Color& begin, const Color& end, Float progress)
  {
    return Color(interpolate(begin.r(), end.r(), progress),
                 interpolate(begin.g(), end.g(), progress),
                 interpolate(begin.b(), end.b(), progress),
                 interpolate(begin.a(), end.a(), progress));
  }

  template<>
  inline Size interpolate(const Size& begin, const Size& end, Float progress)
  {
    return Size(interpolate(begin.w(), end.w(), progress),
                interpolate(begin.h(), end.h(), progress));
  }

  template<>
  inline Rect interpolate(const Rect& begin, const Rect& end, Float progress)
  {
    return Rect(interpolate(begin.top_left(),     end.top_left(),     progress),
                interpolate(begin.bottom_right(), end.bottom_right(), progress));
  }

}

#endif
