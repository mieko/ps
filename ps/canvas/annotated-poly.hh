#ifndef PS_CANVAS_ANNOTATED_POLY_HH
#define PS_CANVAS_ANNOTATED_POLY_HH

#include <ps/geom/color.hh>
#include <ps/geom/polygon.hh>

namespace Ps {

  struct AnnotatedPolyList;

  struct AnnotatedPoly
  {
    enum Type {
      FILL,
      STROKE
    };

    Type    type;
    Mesh2d  polys;
    Color   color;

    AnnotatedPoly(Type type,
                  const Color& color,
                  const Mesh2d& polys);
    
    AnnotatedPoly(const AnnotatedPoly&) = default;

    operator AnnotatedPolyList() const;
  };

  struct AnnotatedPolyList: public std::deque<AnnotatedPoly>
  {
    AnnotatedPolyList(const AnnotatedPolyList& r) = default;
    AnnotatedPolyList() = default;
    AnnotatedPolyList& operator=(const AnnotatedPolyList&) = default;
  };

  inline
  AnnotatedPoly::AnnotatedPoly(AnnotatedPoly::Type type,
                               const Color& color,
                               const Mesh2d& polys)
    : type(type), color(color), polys(polys)
  {
    ;
  }

  inline
  AnnotatedPoly::operator AnnotatedPolyList() const
  {
    AnnotatedPolyList r;
    r.push_back(*this);
    return r;
  }

}

#endif
