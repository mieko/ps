#include <UnitTest++.h>
#include "ps/svg/types/path-data.hh"
#include "ps/svg/render/arc-to-curve.hh"

using namespace Ps::Svg;

SUITE(ArcToCurve) {
  TEST(BasicOperation) {
    PathData d = from_string<PathData>("A 15 15 180 0 1 70 140");
    CHECK_EQUAL(1u, d.size());

    PathData curves = arc_to_curve(0, 0, d[0]);
    CHECK(curves.size() > 0);

    PathOp& last = curves[curves.size() - 1];
    CHECK_EQUAL('C',   last.op);
    CHECK_CLOSE(70.0,  last.argv[4], 0.1);
    CHECK_CLOSE(140.0, last.argv[5], 0.1);
  }

  TEST(AbsVsRel) {
    PathOp left = from_string<PathData>("A 15 15 180 0 1 70 140")[0];
    PathOp left2 = from_string<PathData>("A 15 15 180 0 1 70 140")[0];
    PathOp right = from_string<PathData>("a 15 15 180 0 1 70 140")[0];

    /* make sure our op== is sane */
    CHECK(arc_to_curve(0,0, left)
     == arc_to_curve(0, 0, left2));

    /* abs == rel at 0,0 */
    CHECK(arc_to_curve(0, 0, left)
      == arc_to_curve(0, 0, right));
  }

  TEST(CircleAtZero) {
    #if 0
    /* This should be a circle whose bounding box is 0,0 */
    "m 140,70 a 70, 70 0 1 1 -140,0  "
              " 70, 70 0 1 1  140,0 z"
    #endif
  }
}

int main() {
  return UnitTest::RunAllTests();
}

