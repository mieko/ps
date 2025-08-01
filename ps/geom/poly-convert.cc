#include "poly-convert.hh"

namespace Ps {
  namespace PolyConvert {

    void clipper_to_polygon(const ClipperLib::Polygon& in,
                            Polygon* out)
    {
      assert(out);
      out->clear();
      out->reserve(in.size());
      for (auto& it: in) {
        out->push_back(Ps::Point(Float(it.X) / PS_POINT_FLOAT_TO_INT_SCALE,
                                 Float(it.Y) / PS_POINT_FLOAT_TO_INT_SCALE));
      }
    }

    void polygon_to_clipper(const Polygon& in,
                            ClipperLib::Polygon* out)
    {
      assert(out);
      out->clear();
      out->reserve(in.size());

      for (auto& it: in) {
        out->push_back(ClipperLib::IntPoint(it.x() * PS_POINT_FLOAT_TO_INT_SCALE,
                                            it.y() * PS_POINT_FLOAT_TO_INT_SCALE));
      }
    }

    ClipperLib::Polygon polygon_to_clipper(const Polygon& in)
    {
      ClipperLib::Polygon r;
      polygon_to_clipper(in, &r);
      return r;
    }

    Mesh2d clipper_to_mesh2d(const ClipperLib::Polygons& in)
    {
      Mesh2d out;
      out.reserve(in.size());

      for (auto& it: in) {
        Polygon tmp;
        clipper_to_polygon(it, &tmp);
        out.push_back(tmp);
      }
      return out;
    }

  }
}
