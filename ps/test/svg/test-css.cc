#include <UnitTest++.h>
#include "ps/svg/types/css-style.hh"

using namespace Ps::Svg;

SUITE(CssParse) {
  TEST(CssBasicParse) {
    CssStyle s("my-name: Bob Bobberson; key: value;");
    CHECK_EQUAL(2u, s.size());
    CHECK_EQUAL("Bob Bobberson", s["my-name"]);
    CHECK_EQUAL("value", s["key"]);
  }

  TEST(InvalidLeadingKey) {
    CssStyle s("; im-still-here: one");
    CHECK_EQUAL(1u, s.size());
    CHECK_EQUAL("one", s["im-still-here"]);
  }

  TEST(AcceptsNewlines) {
    CssStyle s("\nname:mouse;\nage:3\nmonths;\nkey\n:\nvalue;");
    CHECK_EQUAL(3u, s.size());
    CHECK_EQUAL("mouse", s["name"]);
    CHECK_EQUAL("3\nmonths", s["age"]);
    CHECK_EQUAL("value", s["key"]);
  }

  TEST(BlankProperties) {
    CssStyle s("one:1; ; three:3;");
    CHECK_EQUAL(2u, s.size());
    CHECK_EQUAL("1", s["one"]);
    CHECK_EQUAL("3", s["three"]);
  }

  TEST(ResetToSemi) {
    CssStyle s("one: 1; two@#$@#$@#$; three:3;");
    CHECK_EQUAL(2u, s.size());
    CHECK_EQUAL("1", s["one"]);
    CHECK_EQUAL("3", s["three"]);
  }

  TEST(WeirdKey) {
    CssStyle s("one two:2; three:3;");
    CHECK_EQUAL(1u, s.size());
    CHECK_EQUAL("3", s["three"]);
  }
}

int main() {
  return UnitTest::RunAllTests();
}

