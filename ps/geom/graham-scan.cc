#include "graham-scan.hh"

#include <vector>
#include <algorithm>
#include <cassert>


/* TODO: Check out Chan's algorithm, it's optimal, but has a larger constant. 
   We can pick a certain threshold of points and use it instead.
   https://gist.github.com/252229 */

namespace Ps {

  namespace {
    /* the sort actually is sensitive to a normal "&& y" cmp */
    struct plain_x_cmp
    {
      bool operator()(Point l, Point r) const
      {
        return l.x < r.x;
      }
    };
  }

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

  /* We frequently want to look at three consecutive points, p0, p1, and p2, and
     determine whether p2 has taken a turn to the left or a turn to the right.

     We can do this by by translating the points so that p1 is at the origin,
     then taking the cross product of p0 and p2. The result will be positive,
     negative, or 0, meaning respectively that p2 has turned right, left, or
     is on a straight line. */
  int GrahamScan::direction(Point p0,
                            Point p1,
                            Point p2)
  {
    return (p0.x - p1.x) * (p2.y - p1.y) - (p2.x - p1.x) * (p0.y - p1.y);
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
