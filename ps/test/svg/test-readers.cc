#include <UnitTest++.h>
#include "ps/svg/parse-util.hh"
#include "ps/svg/types/types.hh"
#include <cmath>

using namespace Ps;
using namespace Ps::Svg;

SUITE(ColorReaders) {
  TEST(BoolReaders) {
    CHECK_EQUAL(true, from_string<bool>("1"));
    CHECK_EQUAL(true, from_string<bool>("true"));
    CHECK_EQUAL(false, from_string<bool>("0"));
    CHECK_THROW(from_string<bool>("mouse"), ParseError);
    CHECK_THROW(from_string<bool>(""), ParseError);
  }

  TEST(DoubleReaders) {
    #ifdef __FAST_MATH__
    #  warning DoubleReaders can (rightfully) fail with -ffast-math
    #endif
    /* None of the Inf/Nan stuff works with -ffast-math without -fno-finite-math-only */
    CHECK_CLOSE(0.1, from_string<Float>("0.1"), 0.001);
    CHECK_CLOSE(-2500.0, from_string<Float>("-2500.0"), 0.001);
    CHECK(! std::isfinite(from_string<Float>("inf")));
    CHECK(! std::isfinite(from_string<Float>("InF")));
    CHECK(std::isnan(from_string<Float>("NaN")));
    CHECK(std::isnan(from_string<Float>("-nan")));
    CHECK(copysign(1.0, from_string<Float>("nan")) > 0.0);
    CHECK(from_string<Float>("-inf") < 0.0);
    CHECK(from_string<Float>("inf") > 0.0);

    CHECK_THROW(from_string<Float>("bic"), ParseError);
    CHECK_THROW(from_string<Float>("2.oh"), ParseError);
    CHECK_THROW(from_string<Float>(""), ParseError);
  }

  TEST(ColorRRGGBB) {
    Color c = from_string<Color>("#ff00ff");
    CHECK_EQUAL("#ff00ff", to_string(c));

    Color d = from_string<Color>("#ff7f3f");
    CHECK_EQUAL("#ff7f3f", to_string(d));

    CHECK_THROW(from_string<Color>(""), ParseError);
  }

  TEST(ColorRGBfunc) {
    Color e = from_string<Color>("rgb(1.0,0.5,0.33)");
    CHECK_EQUAL("#ff7f54", to_string(e));

    Color f = from_string<Color>("rgb ( 1.0 , 1.0, 0.5   )");
    CHECK_EQUAL("#ffff7f", to_string(f));
  }

  TEST(ColorRoundTrip) {
    #ifdef __FAST_MATH__
    #  warning "ColorRoundTrip is expected to fail with -ffast-math"
    #endif
    #if 0
    std::string rt = "#83e94a";
    CHECK_EQUAL(rt, to_string(from_string<Color>(rt)));
    std::string rt2 = "#000";
    CHECK_EQUAL("#000000", to_string(from_string<Color>(rt2)));
    std::string rt3 = "rgb(1,1,1)";
    CHECK_EQUAL("#ffffff", to_string(from_string<Color>(rt3)));
    #endif
  }

  TEST(ColorBadInput) {
    CHECK_THROW( from_string<Color>("#"), ParseError);
    CHECK_THROW( from_string<Color>("#4"), ParseError);
    CHECK_THROW( from_string<Color>("5#fff"), ParseError);
    CHECK_THROW( from_string<Color>("problem?"), ParseError);
    CHECK_THROW( from_string<Color>("aabbcc"), ParseError);
    CHECK_THROW( from_string<Color>("aabbccdd"), ParseError);
  }

  TEST(ColorRGBAbbrev) {
    /* short syntax */
    CHECK_EQUAL(
      to_string(from_string<Color>("#abc")),
      to_string(from_string<Color>("#aabbcc"))
    );
  }

  TEST(Transforms) {
    const Float eps = 0.00001;
    Transform tr = from_string<Transform>("matrix(0.96832447,0.24969527,"
                                          "-0.24969527,0.96832447,0,0)");
    cairo_matrix_t& cm = tr.ctm;
    CHECK_CLOSE(0.96832447,  cm.xx, eps);
    CHECK_CLOSE(0.24969527,  cm.yx, eps);
    CHECK_CLOSE(-0.24969527, cm.xy, eps);
    CHECK_CLOSE(0.96832447, cm.yy, eps);
    CHECK_CLOSE(0.0, cm.x0, eps);
    CHECK_CLOSE(0.0, cm.y0, eps);
  }
}

int main() {
  return UnitTest::RunAllTests();
}

