#include <UnitTest++.h>
#include <cmath>
#include "ps/geom/point.hh"
#include "ps/geom/rect.hh"
#include "ps/geom/polygon.hh"

using namespace Ps;

SUITE(GeometryPrimitives) {
  TEST(BasicPoint) {
    Point pa(0, 0);
    Point pb(100, 100);
    Point pc(100, 100);

    CHECK(pa < pb);
    CHECK(pb > pa);
    CHECK(pb == pc);
    CHECK(pb <= pc);
    CHECK(pb >= pc);
    CHECK_CLOSE(hypot(100,100), pb.dist(pa), 0.001);
  }

  TEST(SignedLignDist) {
    Point la (0.0, 0.0);
    Point lb (10.0, 0.0);

    Point offa = Point(5.0,  5.0);
    Point offb = Point(5.0, -5.0);

    Float da = offa.dist_from_line(la, lb);
    Float db = offb.dist_from_line(la, lb);

    CHECK_CLOSE(5.0, fabs(da), 0.001);
    CHECK_CLOSE(5.0, fabs(db), 0.001);

    CHECK( da >= 0.0 );
    CHECK( db >= 0.0 );
  }

  TEST(PointMath) {
    CHECK_EQUAL(Point(50,50), Point(40, 50) + Point(10, 0));
    CHECK_EQUAL(Point(50,50), Point(60, 70) - Point(10, 20));
  }

  TEST(BasicRect) {
    CHECK(Rect().empty());
    CHECK(! Rect(Point(10,10), Point(12, 10)).empty());

    Rect r(Point(10, 10), Point(60, 60));

    CHECK_EQUAL(50, r.width());
    CHECK_EQUAL(50, r.height());

    CHECK_EQUAL(true,  r.includes(Point(12,12)));
    CHECK_EQUAL(false, r.includes(Point(2,9)));

    CHECK_EQUAL(r.width(), r.translated_to(Point(1000,1000)).width());
  }

  TEST(RectCombine) {
    Rect ra(Point(20, 20), Point(50, 50));
    Rect rb(Point(30, 30), Point(80, 80));
    CHECK_EQUAL(Rect(Point(20,20), Point(80,80)), ra + rb);
  }

  TEST(LineAlgorithms) {
    Point a(0, 0);
    Point b(10, 10);
    Point c(20, 20);

    CHECK(b.on_segment(a, c));
    CHECK(!c.on_segment(a,b));
    CHECK(a.collinear(b,c));
    CHECK(b.collinear(a,c));
    CHECK(b.collinear(b,c));
    CHECK(a.on_segment(a,b));
    CHECK(c.on_segment(b,c));
    CHECK(a.on_segment(b,a));
  }

}

int main() {
  return UnitTest::RunAllTests();
}

