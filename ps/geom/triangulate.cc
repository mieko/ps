#include "triangulate.hh"
#include "point.hh"

#include <ps/ext/libtess2/Include/tesselator.h>

namespace Ps {
  namespace Triangulate {

    Mesh2d triangulate(const Mesh2d& in, bool triangle_strip)
    {
      static_assert(sizeof(Float) == sizeof(TESSreal),
                    "libtess2/Float mismatch");

      assert(! triangle_strip);
      
      TESStesselator* tess2 = tessNewTess(0);
      for (auto& poly: in) {

        Polygon ccw(poly);
        if (! ccw.ccw()) {
          std::reverse(begin(ccw), end(ccw));
        }
        tessAddContour(tess2, 2, &ccw[0], sizeof(Point), ccw.size());
      }

      tessTesselate(tess2, TESS_WINDING_ODD, TESS_POLYGONS, 3, 2, 0);

      const Point* points = (const Point*)tessGetVertices(tess2);
      const int* elems = tessGetElements(tess2);
      size_t n_polys = tessGetElementCount(tess2);

      Mesh2d output;
      output.reserve(n_polys);
      for (int i = 0; i != n_polys; i++) {
        output.push_back(Polygon());
        Polygon& collect = output.back();
        collect.reserve(3);

        collect.push_back(points[ elems[i*3+0] ]);
        collect.push_back(points[ elems[i*3+1] ]);
        collect.push_back(points[ elems[i*3+2] ]);
        if (! collect.ccw()) {
          std::reverse(begin(collect), end(collect));
        }
      }

      tessDeleteTess(tess2);
      return output;
    }

    Mesh2d triangulate(const Polygon& p, bool triangle_strip)
    {
      Mesh2d tmp;
      tmp.push_back(p);
      return triangulate(tmp, triangle_strip);
    }
  }
}

