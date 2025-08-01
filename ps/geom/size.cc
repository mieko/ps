#include "size.hh"
#include "rect.hh"

#include <ostream>

namespace Ps {

  Size::Size(const Rect& rect)
    : w_(rect.width()), h_(rect.height())
  {
    ;
  }

  std::ostream& operator<<(std::ostream& os, const Ps::Size& sz)
  {
    os << "Size(" << sz.w() << "," << sz.h() << ")";
    return os;
  }


}
