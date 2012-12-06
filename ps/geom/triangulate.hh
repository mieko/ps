#ifndef PS_GEOM_TRIANGULATE_HH
#define PS_GEOM_TRIANGULATE_HH

#include "polygon.hh"

namespace Ps {
  namespace Triangulate {
    /* The incoming mesh2d is list of rings and holes */
    Mesh2d triangulate(const Mesh2d& running_poly,
                       bool triangle_strip = false);

    Mesh2d triangulate(const Polygon& p,
                       bool triangle_strip = false);
  }
}

#endif

