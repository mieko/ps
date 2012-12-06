#ifndef PS_SVG_RENDER_PATH_WALKER_HH
#define PS_SVG_RENDER_PATH_WALKER_HH

#include <ps/canvas/pen.hh>

namespace Ps {
  namespace Svg {

    class PathOp;
    class PathData;

    class PathWalker
    {
    public:
      static void draw_path(Pen&, const PathData&);
      static void draw_path_op(Pen&, const PathOp&);
    };

  }
}

#endif
