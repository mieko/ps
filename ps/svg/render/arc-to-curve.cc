#include "arc-to-curve.hh"
#include "agg-bezier-arc.hh"
#include "../types/path-data.hh"


#include <cassert>
#include <vector>

namespace Ps {
  namespace Svg {

    PathData arc_to_curve(Float curx, Float cury,
                          const PathOp& p)
    {
      assert(p.op == 'a' || p.op == 'A');
      assert(p.argc == 7);

      bool relative = (p.op == 'a');
      double xoff = relative ? curx : 0.0;
      double yoff = relative ? cury : 0.0;

      agg::bezier_arc_svg ba(curx, cury,
                             p.argv[0], p.argv[1], /* rx, ry */
                             p.argv[2],            /* angle  */
                             (bool) p.argv[3],     /* large arc */
                             (bool) p.argv[4],     /* sweep */
                             p.argv[5] + xoff,
                             p.argv[6] + yoff);

      PathData r;
      Float  *it = ba.vertices(),
             *end = it + ba.num_vertices();

      assert((ba.num_vertices() - 2) % 6 == 0);
      assert(*(it+0) == curx && *(it+1) == cury);

      /* skip the initial x,y pos we're already at. */
      it += 2;
      while ((end - it) >= 6) {
        r.push_back(PathOp::make('C', *(it+0), *(it+1),
                                      *(it+2), *(it+3),
                                      *(it+4), *(it+5)));
        it += 6;
      }

      assert(end - it == 0);

      return r;
    }
  }
}


