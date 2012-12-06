#include <UnitTest++.h>
#include "ps/svg/types/path-data.hh"

using namespace Ps::Svg;

PathData round_trip(const PathData& d) {
  return from_string<PathData>(d.to_string());
}

SUITE(PathData) {
  TEST(LeadingMAbsoluteImplicitLineTo) {
    /* Test that an 'm' starting a path is read as M, and the implicit
     * lineto's thereafter are still relative. (l vs. L)*/
    PathData d = from_string<PathData>("m 1 2 3 4");
    CHECK_EQUAL(2u, d.size());
    CHECK_EQUAL("M 1 2, l 3 4", d.to_string());
    CHECK_EQUAL(d.to_string(), round_trip(d).to_string());
  }

  TEST(CompressedPaths) {
    PathData d = from_string<PathData>("m3,4l6,7");
    CHECK_EQUAL( "M 3 4, l 6 7", d.to_string());
    CHECK_EQUAL(d.to_string(), round_trip(d).to_string());

    PathData e = from_string<PathData>("a3,4l6,7");
    CHECK_EQUAL("", e.to_string());
  }

  TEST(BasicParsing) {
    PathData d = from_string<PathData>("l 1 2 l 3 4 5 6 7 8 m 9 10");
    CHECK(d.size() == 5);
    CHECK_EQUAL("l 1 2, l 3 4, l 5 6, l 7 8, m 9 10", d.to_string());
    CHECK_EQUAL(d.to_string(), round_trip(d).to_string());
  }

  TEST(ZeroLengthClosePath) {
    PathData d = from_string<PathData>("C 1 2 3 4 5 6 Z m 1 1");
    CHECK_EQUAL(3u,  d.size());
    CHECK_EQUAL('C', d[0].op);
    CHECK_EQUAL(6u,  d[0].argc);
    CHECK_EQUAL(6.0, d[0].argv[5]);
    CHECK_EQUAL('Z', d[1].op);
    CHECK_EQUAL(0u,  d[1].argc);
    CHECK_EQUAL(d.to_string(), round_trip(d).to_string());
  }

  TEST(ArcFlagsRejected) {
    PathData d = from_string<PathData>("a 1.1 2.2 3.3 1 1.0 6.6 1 2 3");
    CHECK_EQUAL(1u, d.size());
    PathData e = from_string<PathData>("a 1.1 2.2 3.3 0.0 1 6.6 1 2 3");
    CHECK_EQUAL(1u, e.size());

    /* These should not throw, but it should result in an empty path */
    PathData f = from_string<PathData>("a 1.1 2.2 3.3 8.0 1 6.6 1 2 3");
    CHECK_EQUAL(0u, f.size());
    PathData g = from_string<PathData>("a 1.1 2.2 3.3 0 10 6.6 1 2 3");
    CHECK_EQUAL(0u, g.size());
  }

  TEST(TruncatedPathParams) {
    PathData d = from_string<PathData>("a 1.1 2.2 3.3 1 1 6.6 1 2 3");
    CHECK_EQUAL("a 1.1 2.2 3.3 1 1 6.6 1", d.to_string());
    CHECK_EQUAL(d.to_string(), round_trip(d).to_string());
  }

  TEST(SkipsWhitespaceAndCommas) {
    PathData d = from_string<PathData>("v,1,2,3 , , 4");
    CHECK_EQUAL(4u, d.size());
    CHECK_EQUAL('v', d[0].op);
    CHECK_EQUAL('v', d[2].op);
    CHECK_EQUAL(1u, d[3].argc);
    CHECK_EQUAL(4.0, d[3].argv[0]);
    CHECK_EQUAL(d.to_string(), round_trip(d).to_string());
  }
}

int main() {
  return UnitTest::RunAllTests();
}

