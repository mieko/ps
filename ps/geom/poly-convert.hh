#ifndef PS_GEOM_POLY_CONVERT_HH
#define PS_GEOM_POLY_CONVERT_HH

#include "polygon.hh"

#include <ps/ext/clipper/clipper.hpp>

namespace Ps {
  namespace PolyConvert {

    enum Translation {
      TRANSLATE_NONE,
      TRANSLATE_USER_TO_DEVICE,
      TRANSLATE_DEVICE_TO_USER
    };

    void                clipper_to_polygon(const ClipperLib::Polygon& in,
                                           Polygon* out);
    Polygon             clipper_to_polygon(const ClipperLib::Polygon& in);

    void                polygon_to_clipper(const Polygon& in,
                                           ClipperLib::Polygon* out);
    ClipperLib::Polygon polygon_to_clipper(const Polygon&);

    Mesh2d              clipper_to_mesh2d(const ClipperLib::Polygons& in);

  }
}

#endif