#ifndef PS_GEOM_DOUGLAS_PEUCKER_HH
#define PS_GEOM_DOUGLAS_PEUCKER_HH

#include "polygon.hh"

/* Polyline simplification algorithm */

namespace Ps {
  namespace DouglasPeucker {
    Polygon simplify(const Polygon& vertices, Float tolerance);
  }
}
 

#endif