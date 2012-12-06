#include <UnitTest++.h>
#include <cstdlib>

#include "ps/asset/resolver.hh"
#include <libgen.h>

/* The testing script makes sure we're in the working directory of the
 * source file before executing.  This makes it really hard to test argv[0]
 * based lookup because the test, as it runs, has a weird name in the build
 * directory, and none of its supporting files are relocated.
 */

using namespace std;
using namespace Ps::Asset;

char* argv0;

TEST(AssetDefaultArgv)
{
  Resolver r(".");
  r.get("i-exist.txt", Resolver::REQUIRE_FILE);

  r["i-exist.txt"];
  CHECK(! r.get("i-exist.txt").empty());
  CHECK_THROW(r.get("i-dont-exist", true), NotFoundError);
}

TEST(AssetWithExplicitBase)
{
  Resolver r("sub");
  r["i-also-exist.txt"];
  CHECK_THROW(r["wtf"], NotFoundError);
}

TEST(AssetWithEnv)
{
  setenv("TROLL_DATA", "./sub", 1);
  Resolver r = Resolver::from_env("TROLL_DATA");
  r["i-also-exist.txt"];
}

TEST(AssetSub)
{
  Resolver primary(".");
  Resolver sub(primary, "sub");
  sub["i-also-exist.txt"];
}

TEST(WorthlessArgv0Test)
{
  /* Best we can really do: at least sanity check our location detection to
   * the dirname(argv[0]). */

  Resolver r;
  char* t1 = realpath(argv0, 0);
  char* t2 = realpath(r.base().c_str(), 0);
  CHECK_EQUAL(std::string(dirname(t1)), std::string(t2));
  free(t1);
  free(t2);
}

int main(int argc, char* argv[])
{
  argv0 = argv[0];
  return UnitTest::RunAllTests();
}

