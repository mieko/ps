#include "rect.hh"
#include "size.hh"

#include <ostream>

namespace Ps {

  Rect::Rect(const Point top_left, const Size& sz)
    : tl(top_left),
      br(tl.x + sz.w, tl.y + sz.h)
  {
    ;
  }

  Rect::Rect(const Size& sz)
    : tl(0, 0),
      br(sz.w, sz.h)
  {
    ;
  }

  Rect Rect::operator+(const Rect& rhs) const
  {
    if (rhs.empty())
      return *this;
    if (empty())
      return rhs;

    Float minx = std::min(tl.x, rhs.tl.x),
          miny = std::min(tl.y, rhs.tl.y),
          maxx = std::max(br.x, rhs.br.x),
          maxy = std::max(br.y, rhs.br.y);
    return Rect(Point(minx, miny), Point(maxx, maxy));
  }

  bool Rect::intersects(const Rect& r2) const
  {
    const Rect& r1 = *this;

    return ! (r2.left() > r1.right() ||
              r2.right() < r1.left() ||
              r2.top() > r1.bottom() ||
              r2.bottom() < r1.top());
  }

  Rect Rect::intersection(const Rect& rhs) const
  {
    if (! intersects(rhs))
      return Rect(Point(0,0), Size(0,0));
    return Rect(Point(std::max(left(), rhs.left()), std::max(top(), rhs.top())),
                Point(std::min(right(), rhs.right()), std::min(bottom(), rhs.bottom())));
  }


  std::ostream& operator<<(std::ostream& os, const Ps::Rect& r)
  {
    return os << "Rect(" << r.top_left().x << "," << r.top_left().y
    <<      " [" << r.width() << "," << r.height() << "])";
  }

}
