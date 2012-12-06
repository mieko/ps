#ifndef PS_GEOM_RECT_HH
#define PS_GEOM_RECT_HH

#include "point.hh"

#include <algorithm>
#include <cassert>
#include <iosfwd>

namespace Ps {

  class Size;

  class Rect
  {
  public:
    Rect();
    Rect(Point top_left, Point bottom_right);
    Rect(Point top_left, const Size& sz);
    Rect(const Size&); /* implicit */

    Rect(Float x, Float y, Float w, Float h);

    static Rect zero();

    bool   operator==(const Rect& rhs) const;
    bool   operator!=(const Rect& rhs) const;
    Rect   operator+ (const Rect& rhs) const;
    Rect&  operator+=(const Rect& rhs);
    Rect   operator*(Float d) const;

    bool   empty() const;
    Float  area() const;
    Float  width() const;
    Float  height() const;

    Float  w() const;
    Float  h() const;
    Float  x() const;
    Float  y() const;
    Float  x2() const;
    Float  y2() const;

    Float  left() const;
    Float  top() const;
    Float  right() const;
    Float  bottom() const;

    Point  top_left() const;
    Point  top_right() const;
    Point  bottom_left() const;
    Point  bottom_right() const;


    Point  center() const;

    bool   includes(Point pt) const;

    bool   includes(const Rect& rhs) const;

    bool   intersects(const Rect& rhs) const;
    Rect   intersection(const Rect& rhs) const;

    Rect   translated_to(Point p) const;
    Rect   centered_on(Point t) const;
    Rect   floor_ceil() const;

    Point  clamp_point(Point p);

  private:
    Point tl;
    Point br;
  };

  inline Rect::Rect()
    : tl(0,0), br(0,0)
  {
    ;
  }

  inline Rect::Rect(Point top_left, Point bottom_right)
    : tl(top_left), br(bottom_right)
  {
    assert(top_left.x <= bottom_right.x && top_left.y <= bottom_right.y);
    assert(height() >= 0);
    assert(width() >= 0);
  }

  inline Rect::Rect(Float x, Float y, Float w, Float h)
    : tl(x,y), br(x+w, h+y)
  {
    ;
  } 

  inline Rect Rect::zero()
  {
    return Rect(0, 0, 0, 0);
  }

  inline bool Rect::operator==(const Rect& rhs) const
  {
    return tl == rhs.tl && br == rhs.br;
  }

  inline bool Rect::operator!=(const Rect& rhs) const
  {
    return !(*this == rhs);
  }

  inline Rect& Rect::operator+=(const Rect& rhs)
  {
    *this = *this + rhs;
    return *this;
  }

  inline Rect Rect::operator*(Float d) const
  {
    return Rect(tl * d, br * d);
  }

  inline bool Rect::empty() const
  {
    return tl == br;
  }

  inline Float Rect::area() const
  {
    return width() * height();
  }

  inline Float Rect::width() const
  {
    return br.x - tl.x;
  }

  inline Float Rect::height() const
  {
    return br.y - tl.y;
  }

  inline Float Rect::w() const
  {
    return width();
  }

  inline Float Rect::h() const
  {
    return height();
  }

  inline Float Rect::x() const
  {
    return tl.x;
  }

  inline Float Rect::y() const
  {
    return tl.y;
  }

  inline Float Rect::x2() const
  {
    return br.x;
  }

  inline Float Rect::y2() const
  {
    return br.y;
  }

  inline Float Rect::left() const
  {
    return tl.x;
  }

  inline Float Rect::top() const
  {
    return tl.y;
  }

  inline Float Rect::right() const
  {
    return br.x;
  }

  inline Float Rect::bottom() const
  {
    return br.y;
  }

  inline Point Rect::top_left() const
  {
    return tl;
  }

  inline Point Rect::top_right() const
  {
    return Point(right(), top());
  }

  inline Point Rect::bottom_left() const
  {
    return Point(left(), bottom());
  }

  inline Point Rect::bottom_right() const
  {
    return br;
  }

  inline Point Rect::center() const
  {
    return Point(tl.x + width() * 0.5,
                 tl.y + height() * 0.5);
  }

  inline bool Rect::includes(Point pt) const
  {
    return (pt.x >= tl.x && pt.y >= tl.y) && (pt.x < br.x && pt.y < br.y);
  }

  inline bool Rect::includes(const Rect& rhs) const
  {
    return includes(rhs.tl) && includes(rhs.br);
  }

  inline Rect Rect::translated_to(Point p) const
  {
    return Rect(p, Point(p.x + width(), p.y + height()));
  }

  inline Rect Rect::centered_on(Point t) const
  {
    Float w5 = width()  * 0.5;
    Float h5 = height() * 0.5;
    return Rect(Point(t.x - w5, t.y - h5),
                Point(t.x + w5, t.y + h5));
  }

  inline Rect Rect::floor_ceil() const
  {
    return Rect(Point(floor(tl.x), floor(tl.y)),
                Point(floor(br.x), floor(br.y)));
  }

  inline Point Rect::clamp_point(Ps::Point p)
  {
    return Point(p.x < tl.x
                   ? tl.x : p.x > br.x
                     ? br.x : p.x,
                 p.y < tl.y
                   ? tl.y : p.y > br.y
                     ? br.y : p.y);
  }

  std::ostream& operator<<(std::ostream& os, const Ps::Rect& r);
}


#endif
