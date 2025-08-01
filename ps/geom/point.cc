#include "point.hh"

#include <iostream>
namespace Ps {
  ::std::ostream& operator<<(::std::ostream& os, const Point& pt)
  {
    return os << "Point(" << pt.x() << "," << pt.y() << ")";
  }
}