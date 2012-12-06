#include <UnitTest++.h>
#include "ps/svg/dom/shape-element.hh"
#include "ps/svg/types/path-data.hh"

using namespace Ps;
using namespace Ps::Svg;

void make_rect(RectElement* r)
{
  r->x        = 584.05267;
  r->y        = 1371.8729;
  r->width    = 216.55142;
  r->height   = 112.69513;
  r->rx       = 0;
  r->ry       = 0;
}

TEST(RectToPath)
{
  RectElement r(0);
  make_rect(&r);

  PathData pd;
  pd.push_back(PathOp::make('M', r.x, r.y));
  pd.push_back(PathOp::make('L', r.x+r.width, r.y));
  pd.push_back(PathOp::make('L', r.x+r.width, r.y+r.height));
  pd.push_back(PathOp::make('L', r.x, r.y+r.height));
  pd.push_back(PathOp::make('Z'));

  CHECK_EQUAL(r.to_path().to_string(), pd.to_string());
}


int main() {
  return UnitTest::RunAllTests();
}

