#include "polygon.hh"
#include "graham-scan.hh"
#include "douglas-peucker.hh"
#include "triangulate.hh"

#include <algorithm>
#include <cstring>
#include <vector>

namespace Ps {
  Polygon::Polygon(const Rect& rect)
    : std::vector<Point>()
  {
    reserve(4);
    push_back(rect.top_left());
    push_back(rect.bottom_left());
    push_back(rect.bottom_right());
    push_back(rect.top_right());
//    std::reverse(this->begin(), this->end());
//    assert(rect.empty() || this->ccw());
  }

  Rect Polygon::bounding_rect() const
  {
    if (size() == 0)
      return Rect();

    const_iterator it = begin();

    Float minx = it->x, maxx = it->x,
           miny = it->y, maxy = it->y;

    for (it = begin(); it != end(); ++it) {
      minx = std::min(minx, it->x);
      maxx = std::max(maxx, it->x);
      miny = std::min(miny, it->y);
      maxy = std::max(maxy, it->y);
    }
    return Rect(Point(minx, miny), Point(maxx, maxy));
  }


  bool Polygon::convex() const
  {
    assert(size() >= 3);

    int first_sign = 2;
    for (size_t i = 0; i != size(); ++i) {
      Point a = (*this)[prev_index(i)];
      Point b = (*this)[i];
      Point c = (*this)[next_index(i)];

      Float d = b.signed_dist_from_line(a, c);
      int sign = (d == 0.0 ? 0 : (d < 0.0 ? -1 : 1));

      if (sign == 0)
        continue;

      if (first_sign == 2)
        first_sign = sign;

      if (sign != first_sign)
        return false;
    }
    return true;    
  }

  Polygon Polygon::convex_hull() const
  {
    GrahamScan g(*this);
    return g.process();    
  }

  Polygon Polygon::without_collinear(Float threshold) const
  {
    if (size() < 3)
      return *this;

    Polygon simplified;
    for (size_t i = 0; i != size(); ++i) {
      Point prev    = (*this)[prev_index(i)];
      Point current = (*this)[i];
      Point next    = (*this)[next_index(i)];

      if (! current.collinear(prev, next, threshold))
        simplified.push_back(current);
    }

    if (simplified.front() == simplified.back())
      simplified.pop_back();

    return simplified;    
  }

  Polygon Polygon::simplified(Float tolerance) const
  {
    return DouglasPeucker::simplify(*this, tolerance);
  }


  Polygon Polygon::translated(Point p) const
  {
    Polygon out;

    for (auto& vtx: *this)
      out.push_back(vtx + p);
    return out;
  }

  void Polygon::signed_area_with_centroid(Float* oarea,
                                          Point* ocentroid) const
  {
    assert(oarea || ocentroid);
    assert(this->size() >= 3);

    Point r = Point(0, 0);
    Float signed_area = 0.0;

    for (const_iterator it = begin(); it != end()-1; ++it) {
      Point pt0 = *it;
      Point pt1 = *(it+1);
      Float a = pt0.x * pt1.y - pt1.x * pt0.y;
      signed_area += a;
      r.x += (pt0.x + pt1.x) * a;
      r.y += (pt0.y + pt1.y) * a;
    }

    /* Handle last */
    Point pt0 = this->back();
    Point pt1 = this->front();
    Float a = pt0.x * pt1.y - pt1.x * pt0.y;
    signed_area += a;
    r.x += (pt0.x + pt1.x) * a;
    r.y += (pt0.y + pt1.y) * a;

    signed_area *= 0.5;
    r.x /= (6 * signed_area);
    r.y /= (6 * signed_area);

    if (oarea)
      *oarea = signed_area;

    if (ocentroid)
      *ocentroid = r;
  }

  int Polygon::orientation() const
  {
    Float d;
    signed_area_with_centroid(&d, nullptr);
    return d < 0.0 ? -1 : (d > 0.0 ? 1 : 0);
  }

  bool Polygon::cw() const
  {
    return orientation() > 0;
  }

  bool Polygon::ccw() const
  {
    return orientation() < 0;
  }

  /* http://local.wasp.uwa.edu.au/~pbourke/geometry/insidepoly/ */
  bool Polygon::includes(Point p) const
  {
    const Polygon& poly = *this;
    bool c = false;
    for (size_t i = 0, j = size() - 1; i != size(); j = i++) {
      if (((( poly[i].y <= p.y) && (p.y < poly[j].y)) ||
            (( poly[j].y <= p.y) && (p.y < poly[i].y))) &&
          (p.x < ( poly[j].x - poly[i].x) * (p.y - poly[i].y)
                    / (poly[j].y - poly[i].y) + poly[i].x)) {
        c = !c;
      }
    }
    return c;
  }


  std::ostream& operator<<(std::ostream& os, const Ps::Polygon& r)
  {
    os << "Polygon(";
    for (auto& vtx: r) {
      os << vtx.x << "," << vtx.y << "; ";
    }
    os << ")";
    return os;
  }

  /* Mesh2d */

  Mesh2d Polygon::triangulated(bool triangle_strip) const
  {
    return ::Ps::Triangulate::triangulate(*this, triangle_strip);
  }


  Polygon Mesh2d::point_cloud() const
  {
    Polygon r;
    for (auto& poly: *this) {
      for (auto& vtx: poly) {
        r.push_back(vtx);
      }
    }
    return r;
  }

  Mesh2d  Mesh2d::triangulated(bool triangle_strip) const
  {
    return ::Ps::Triangulate::triangulate(*this, triangle_strip);
  }

  std::ostream& operator<<(std::ostream& os, const Ps::Mesh2d& r)
  {
    os << "Mesh2D([" << r.size() << "] ";
    for (auto& poly: r) {
      os << poly << " ";
    }
    os << ")";
    return os;
  }


}

