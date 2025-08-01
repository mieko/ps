#include "polygon.hh"
#include "triangulate.hh"

#include <algorithm>
#include <cstring>
#include <cassert>
#include <vector>

namespace Ps {

  namespace {

    /* Polyline Simplification Algorithm */
    namespace DouglasPeucker {
      
      void simplify_section(const Polygon& pts,
                            Float tolerance,
                            size_t i, size_t j,
                            std::vector<bool>* mark_map,
                            size_t omitted = 0)
      {
        /* make sure we always return 2 points. */
        if (pts.size() - omitted <= 2)
          return;

        assert(mark_map && mark_map->size() == pts.size());

        if ((i + 1) == j) {
          return;
        }

        Float max_distance = -1.0f;
        size_t max_index = i;

        for (size_t k = i + 1; k < j; k++) {
          Float distance = abs(pts[k].dist_from_line(pts[i], pts[j]));

          if (distance > max_distance) {
            max_distance = distance;
            max_index = k;
          }
        }

        if (max_distance <= tolerance) {
          for (size_t k = i + 1; k < j; k++) {
            (*mark_map)[k] = false;
            ++omitted;
          }
        } else {
          simplify_section(pts, tolerance, i, max_index, mark_map, omitted);
          simplify_section(pts, tolerance, max_index, j, mark_map, omitted);
        }
      }


      Polygon simplify(const Polygon& vertices, Float tolerance)
      {
        std::vector<bool> mark_map(vertices.size(), true);

        simplify_section(vertices, tolerance, 0, vertices.size() - 1, &mark_map);

        Polygon result;
        for (size_t i = 0; i != vertices.size(); ++i) {
          if (mark_map[i]) {
            result.push_back(vertices[i]);
          }
        }
        
        return result;
      }
    }

    /* Convex Hull algorithm */
    namespace GrahamScan {

      struct plain_x_cmp
      {
        bool operator()(Point l, Point r) const
        {
          return l.x() < r.x();
        }
      };

      class GrahamScan
      {
      public:
        explicit GrahamScan(const Polygon& raw_points);
        Polygon process();

      private:
        void  partition_points();
        void  build_hull();
        void  build_half_hull(Polygon input, Polygon& output, int factor);
        int   direction(Point p0, Point p1, Point p2);

        Polygon raw_points;

        Point   left;
        Point   right;

        Polygon upper_partition_points;
        Polygon lower_partition_points;
        
        Polygon lower_hull;
        Polygon upper_hull;
      };

      GrahamScan::GrahamScan(const Polygon& raw_points)
        : raw_points(raw_points)
      {
        ;
      }

      void GrahamScan::partition_points()
      {
        std::sort(begin(raw_points), end(raw_points), plain_x_cmp());

        /* The far left and far right points, remove them from the
         sorted sequence and store them in special members */
        left = raw_points.front();
        raw_points.erase(begin(raw_points));
        right = raw_points.back();
        raw_points.pop_back();

        /* Now put the remaining points in one of the two output sequences */
        for (auto& rp: raw_points) {
          if (direction(left, right, rp) < 0) {
            upper_partition_points.push_back(rp);
          } else {
            lower_partition_points.push_back(rp);
          }
        }
      }


      /* Building the hull consists of two procedures: building the lower and
       then the upper hull. The two procedures are nearly identical - the main
       difference between the two is the test for convexity. When building the
       upper hull, our rull is that the middle point must always be *above* the
       line formed by its two closest neighbors. When building the lower hull,
       the rule is that point must be *below* its two closest neighbors. We pass
       this information to the building routine as the last parameter, which is
       either -1 or 1.  */
      void GrahamScan::build_hull()
      {
        build_half_hull(lower_partition_points, lower_hull, 1);
        build_half_hull(upper_partition_points, upper_hull, -1);
      }

      /* This is the method that builds either the upper or the lower half convex
       hull. It takes as its input a copy of the input array, which will be the
       sorted list of points in one of the two halfs. It produces as output a list
       of the points in the corresponding convex hull.

       The factor should be 1 for the lower hull, and -1 for the upper hull. */
      void GrahamScan::build_half_hull(Polygon input, Polygon& output, int factor)
      {
        /* The hull will always start with the left point, and end with the right
         point. According, we start by adding the left point as the first point
         in the output sequence, and make sure the right point is the last point
         in the input sequence. */
        input.push_back(right);
        output.push_back(left);

        /* The construction loop runs until the input is exhausted */
        while (! input.empty()) {
          /* Repeatedly add the leftmost point to the null, then test to see
           if a convexity violation has occured. If it has, fix things up
           by removing the next-to-last point in the output suqeence until
           convexity is restored. */
          output.push_back(input.front());

          input.erase(begin(input));
          while (output.size() >= 3) {
            size_t last = output.size() - 1;
            if (factor * direction(output[ last - 2 ],
                                   output[ last ],
                                   output[ last - 1 ] ) <= 0) {
              output.erase(begin(output) + (last - 1));
            } else {
              break;
            }
          }
        }
      }

      /* We frequently want to look at three consecutive points, p0, p1, and p2, 
         and determine whether p2 has taken a turn to the left or a turn to the 
         right.

       We can do this by by translating the points so that p1 is at the origin,
       then taking the cross product of p0 and p2. The result will be positive,
       negative, or 0, meaning respectively that p2 has turned right, left, or
       is on a straight line. */
      int GrahamScan::direction(Point p0,
                                Point p1,
                                Point p2)
      {
        return (p0.x() - p1.x()) * (p2.y() - p1.y())
        - (p2.x() - p1.x()) * (p0.y() - p1.y());
      }

      Polygon GrahamScan::process()
      {
        if (raw_points.size() < 4) {
          return Polygon(raw_points);
        }
        
        partition_points();
        build_hull();
        
        for (auto& it: upper_hull) {
          if (! (it == left || it == right)) {
            lower_hull.push_back(it);
          }
        }
        
        if (! lower_hull.ccw())
          std::reverse(begin(lower_hull), end(lower_hull));
        
        assert(lower_hull.convex());
        return lower_hull;
      }

    }

  }


  /* Normal Polygon implementation */
  Polygon::Polygon(const Rect& rect)
    : std::vector<Point>()
  {
    reserve(4);
    push_back(rect.top_left());
    push_back(rect.bottom_left());
    push_back(rect.bottom_right());
    push_back(rect.top_right());

    assert(rect.empty() || this->ccw());
  }

  Rect Polygon::bounding_rect() const
  {
    if (size() == 0) {
      return Rect::zero();
    }

    const_iterator it = begin();

    Float minx = it->x(), maxx = it->x(),
          miny = it->y(), maxy = it->y();

    for (; it != end(); ++it) {
      minx = std::min(minx, it->x());
      maxx = std::max(maxx, it->x());
      miny = std::min(miny, it->y());
      maxy = std::max(maxy, it->y());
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
      int sign = (d == 0.0f ? 0 : (d < 0.0f ? -1 : 1));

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
    return GrahamScan::GrahamScan(*this).process();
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

    if (simplified.front() == simplified.back()) {
      simplified.pop_back();
    }

    return simplified;
  }

  Polygon Polygon::simplified(Float tolerance) const
  {
    return DouglasPeucker::simplify(*this, tolerance);
  }


  Polygon Polygon::translated(Point p) const
  {
    Polygon out;

    for (auto& vtx: *this) {
      out.push_back(vtx + p);
    }
    
    return out;
  }

  void Polygon::signed_area_with_centroid(Float* oarea,
                                          Point* ocentroid) const
  {
    assert(oarea || ocentroid);
    assert(this->size() >= 3);

    Point r = Point(0, 0);
    Float signed_area = 0.0f;

    for (const_iterator it = begin(); it != end()-1; ++it) {
      Point pt0 = *it;
      Point pt1 = *(it+1);
      Float a = pt0.x() * pt1.y() - pt1.x() * pt0.y();
      signed_area += a;

      r.set_x(r.x() + ((pt0.x() + pt1.x()) * a));
      r.set_y(r.y() + ((pt0.y() + pt1.y()) * a));
    }

    /* Handle last */
    Point pt0 = this->back();
    Point pt1 = this->front();
    Float a = pt0.x() * pt1.y() - pt1.x() * pt0.y();
    signed_area += a;

    r.set_x(r.x() + ((pt0.x() + pt1.x()) * a));
    r.set_y(r.y() + ((pt0.y() + pt1.y()) * a));

    signed_area *= 0.5f;
    r.set_x(r.x() / (6 * signed_area));
    r.set_y(r.y() / (6 * signed_area));

    if (oarea) {
      *oarea = signed_area;
    }

    if (ocentroid) {
      *ocentroid = r;
    }
  }

  int Polygon::orientation() const
  {
    Float d;
    signed_area_with_centroid(&d, nullptr);
    return d < 0.0f ? -1 : (d > 0.0f ? 1 : 0);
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
      if (((( poly[i].y() <= p.y()) && (p.y() < poly[j].y())) ||
            (( poly[j].y() <= p.y()) && (p.y() < poly[i].y()))) &&
          (p.x() < ( poly[j].x() - poly[i].x()) * (p.y() - poly[i].y())
                    / (poly[j].y() - poly[i].y()) + poly[i].x())) {
        c = !c;
      }
    }
    return c;
  }


  std::ostream& operator<<(std::ostream& os, const Ps::Polygon& r)
  {
    os << "Polygon(";
    for (auto& vtx: r) {
      os << vtx.x() << "," << vtx.y() << "; ";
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

