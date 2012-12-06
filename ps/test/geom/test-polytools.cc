#include <UnitTest++.h>

#include "ps/geom/polygon.hh"
#include "ps/geom/poly-tools.hh"

using namespace Ps;

Polygon test_poly()
{
  Polygon p;
  p.add(0.0, 0.0);
  p.add(0.0, 100.0);
  p.add(100.0, 100.0);
  p.add(50.0, 50.0);
  p.add(25.0, 25.0);
  return p;
}

/* test_poly rotated */
Polygon test_poly_2()
{
  Polygon p;
  p.add(100.0, 100.0);
  p.add( 50.0,  50.0);
  p.add( 25.0,  25.0);
  p.add(  0.0,   0.0);
  p.add(  0.0, 100.0);
  return p;
}

Polygon test_nonconvex()
{
  Polygon p;
  p.add(0,     0);    //  .--------
  p.add(0,   100);    //  |     -
  p.add(100, 100);    //  |   -
  p.add(50,   50);    //  |     -
  p.add(100,   0);    //  |_______-
  return p;
}

TEST(PrevNext)
{
  Polygon p = test_poly();

  /* first, check the -1 edge case */
  Point a = p[p.prev_index(0)];
  Point b = p[0];
  Point c = p[p.next_index(0)];

  CHECK_EQUAL(Point(25.0,  25.0), a);
  CHECK_EQUAL(Point( 0.0,   0.0), b);
  CHECK_EQUAL(Point( 0.0, 100.0), c);

  /* now the over the edge of the end */

  CHECK_EQUAL(4u, p.next_index(3));
  CHECK_EQUAL(0u, p.next_index(4));
}

TEST(RemoveCollinear)
{
  Polygon p = PolyTools::remove_collinear(test_poly(), 1.0);
  CHECK_EQUAL(3u, p.size());

  Polygon p2 = PolyTools::remove_collinear(test_poly_2(), 1.0);
  CHECK_EQUAL(3u, p.size());
}

TEST(CwVsCCW)
{
  CHECK(test_poly().ccw());

  Polygon revd = test_poly();
  std::reverse(revd.begin(), revd.end());
  CHECK(revd.cw());
}

TEST(Convexity)
{
  CHECK(  PolyTools::convex(test_poly()));
  CHECK(  PolyTools::convex(test_poly_2()));
  CHECK(! PolyTools::convex(test_nonconvex()));
}


int main()
{
  return UnitTest::RunAllTests();
}

