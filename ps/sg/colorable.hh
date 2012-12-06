#ifndef PS_SG_TINTABLE_HH
#define PS_SG_TINTABLE_HH

#include <ps/geom/color.hh>

namespace Ps {
  namespace Sg {

    class Colorable
    {
    public:
      virtual void  set_color(const Color&) = 0;
      virtual Color color() const = 0;
    };
    
  }
}

#endif
