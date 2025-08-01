
#include "path-walker.hh"

#include <ps/svg/render/arc-to-curve.hh>
#include <ps/svg/types/path-data.hh>

#include <cassert>


namespace Ps {
  namespace Svg {


    void PathWalker::draw_path(Pen& p, const Ps::Svg::PathData& pd)
    {
      for (auto& it: pd) {
        draw_path_op(p, it);
      }
    }

    void PathWalker::draw_path_op(Pen& p, const PathOp& pop)
    {
      const Float* argv = pop.argv;

      Point cur = p.has_current_point() ? p.current_point() : Point::zero();
      switch (pop.op) {
        case 'Z':
        case 'z':   p.close_path();                           break;
        case 'M':      p.move_to(Point(argv[0], argv[1]));    break;
        case 'm':  p.rel_move_to(Point(argv[0], argv[1]));    break;
        case 'L':      p.line_to(Point(argv[0], argv[1]));    break;
        case 'l':  p.rel_line_to(Point(argv[0], argv[1]));    break;
        case 'H':      p.line_to(Point(argv[0], cur.y()));    break;
        case 'h':  p.rel_line_to(Point(argv[0], 0.0));        break;
        case 'V':      p.line_to(Point(cur.x(), argv[0]));    break;
        case 'v':  p.rel_line_to(Point(0.0, argv[0]));        break;
        case 'C':     p.curve_to(Point(argv[0], argv[1]),
                                 Point(argv[2], argv[3]),
                                 Point(argv[4], argv[5]));    break;
        case 'c': p.rel_curve_to(Point(argv[0], argv[1]),
                                 Point(argv[2], argv[3]),
                                 Point(argv[4], argv[5]));    break;
        case 'A':
        case 'a': {
          PathData curves = arc_to_curve(cur.x(), cur.y(), pop);

          for (auto& it: curves) {
            assert(it.op == 'C' && it.argc == 6);
            const Float* cv = it.argv;
            p.curve_to(Point(cv[0],cv[1]),
                       Point(cv[2],cv[3]),
                       Point(cv[4],cv[5]));
          }

          break;
        }

        default:
          assert(false);
      }
    }

  }
}