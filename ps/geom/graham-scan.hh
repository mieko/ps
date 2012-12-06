#ifndef PS_GEOM_GRAHAM_SCAN_HH
#define PS_GEOM_GRAHAM_SCAN_HH

/* Graham Scan computes the convex hull of a set of points.  This is the
   engine that drives Polygon::convex_hull */

#include "polygon.hh"

namespace Ps {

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

}

#endif