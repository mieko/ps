#ifndef PS_GEOM_POLYGON_HH
#define PS_GEOM_POLYGON_HH

#include "point.hh"
#include "rect.hh"

#include <vector>
#include <iosfwd>

namespace Ps {

  class Mesh2d;
  
  class Polygon: public ::std::vector<Point>
  {
  public:
    Polygon();
    Polygon(size_t i, Point p);
    explicit Polygon(const Rect&);

    template<typename InputIterator>
    Polygon(InputIterator a, InputIterator b);

    Rect        bounding_rect() const;

    bool        convex() const;
    Polygon     convex_hull() const;

    Polygon     without_collinear(Float threshold = 0.0f) const;
    Polygon     simplified(Float tolerance) const;

    void        signed_area_with_centroid(Float* signed_area,
                                          Point* centroid) const;
    Point       centroid() const;
    Float       signed_area() const;
    Float       area() const;

    void        add(Point p);
    void        add(Float x, Float y);
    size_t      next_index(size_t i) const;
    size_t      prev_index(size_t i) const;
    Polygon     translated(Point p) const;

    int         orientation() const;
    bool        cw() const;
    bool        ccw() const;
    bool        includes(Point p) const;

    Mesh2d      triangulated(bool triangle_strip = false) const;

  public:
    static bool clockwise3(Point a, Point b, Point c);
    static int  orientation3(Point a, Point b, Point c);
  };



  class Mesh2d: public ::std::vector<Polygon>
  {
  public:
    Polygon point_cloud() const;
    Mesh2d  triangulated(bool convex_only = false) const;
  };


  inline Polygon::Polygon()
    : std::vector<Point>()
  {
    ;
  }

  template<typename InputIterator>
  inline Polygon::Polygon(InputIterator a, InputIterator b)
    : std::vector<Point>(a, b)
  {
    ;
  }

  inline Polygon::Polygon(size_t i, Point p)
    : std::vector<Point>(i, p)
  {
    ;
  }

  inline Point Polygon::centroid() const
  {
    Point p;
    signed_area_with_centroid(0, &p);
    return p;
  }

  inline Float Polygon::signed_area() const
  {
    Float d;
    signed_area_with_centroid(&d, 0);
    return d;
  }

  inline Float Polygon::area() const
  {
    return std::fabs(signed_area());
  }

  inline void Polygon::add(Point p)
  {
    push_back(p);
  }

  inline void Polygon::add(Float x, Float y)
  {
    push_back(Point(x,y));
  }

  inline size_t Polygon::next_index(size_t i) const
  {
    return i + 1 == size() ? 0 : i + 1;
  }

  inline size_t Polygon::prev_index(size_t i) const
  {
    return i == 0 ? size() - 1 : i - 1;
  }

  /* TODO: These should be special cased to avoid Polygon allocation*/
  inline bool Polygon::clockwise3(Point a, Point b, Point c)
  {
    const Point t[] = {a, b, c};
    return Polygon(t + 0, t + 3).cw();
  }

  inline int Polygon::orientation3(Point a, Point b, Point c)
  {
    const Point t[] = {a, b, c};
    return Polygon(t + 0, t + 3).orientation();
  }


  std::ostream& operator<<(std::ostream& os, const Ps::Polygon& r);
  std::ostream& operator<<(std::ostream& os, const Ps::Mesh2d& r);

}
#endif
