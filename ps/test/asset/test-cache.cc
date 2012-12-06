#include <UnitTest++.h>
#include <string>
#include <stdexcept>

#include "ps/asset/cache.hh"

using namespace std;
using namespace Ps::Asset;

std::string k = "troll";

TEST(CacheCommon)
{
  Cache cache;
  CHECK(! cache.test<string>(k));
  cache.put<string>(k, new string("indeed"));
  CHECK(cache.test<string>(k));
  CHECK_EQUAL(*(cache.peek<string>(k)), string("indeed"));
  cache.release<string>(k);
  CHECK(! cache.test<string>(k));
}

TEST(CacheRefct)
{
  Cache cache;
  cache.put<string>(k, new string("indeed"));
  cache.get<string>(k);
  CHECK(cache.peek<string>(k));
  cache.release<string>(k);
  CHECK(cache.peek<string>(k));
  cache.release<string>(k);
  CHECK(! cache.peek<string>(k));
}

TEST(CacheLoader)
{
  Cache cache;
  cache.load<string>(k, "awesome");
  CHECK(cache.peek<string>(k));
  cache.release<string>(k);
  CHECK(! cache.peek<string>(k));
}

TEST(CacheError)
{
  Cache cache;
  cache.put<string>(k, new string("awesome"));
  CHECK_THROW(cache.get<int>(k), runtime_error);
  cache.release<string>(k);
}

int main(int argc, char* argv[])
{
  return UnitTest::RunAllTests();
}

