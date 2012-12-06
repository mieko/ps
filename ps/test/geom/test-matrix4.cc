#include <UnitTest++.h>
#include <cmath>
#include "ps/geom/point.hh"
#include "ps/geom/matrix4.hh"

using namespace Ps;

TEST(BasicOps) {
  double eps = 0.000001;

  Matrix4 m;
  CHECK(m.is_identity());
  CHECK(Matrix4() == m);
  CHECK(m.transform_point(Point(5, 5)) == Point(5, 5));

  m.translate(Point(5,5));
  CHECK(m.transform_point(Point(0,0)) == Point(5, 5));

  m = Matrix4();
  m.scale(2.0, 2.0, 1.0);
  CHECK_CLOSE(Point(20, 20), m.transform_point(Point(10, 10)), eps);

  m = Matrix4();
  m.rotate(90.0, 0.0, 0.0, 1.0);
  CHECK_CLOSE(m.transform_point(Point(10, 10)), Point(-10, 10), eps);

  m = Matrix4();
  m.translate(Point(10, 10));
  m.rotate(-90, 0.0, 0.0, 1.0);
  CHECK_CLOSE(Point(10, 10), Point(0,0) * m, eps);
}


int main() {
  return UnitTest::RunAllTests();
}

