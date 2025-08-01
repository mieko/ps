#ifndef PS_SVG_RENDER_ARC_TO_CURVE_HH
#define PS_SVG_RENDER_ARC_TO_CURVE_HH

#include "../types/path-data.hh"

namespace Ps {
  namespace Svg {
    PathData arc_to_curve(Float curx,
                          Float cury,
                          const PathOp& p);
  }
}


#endif
