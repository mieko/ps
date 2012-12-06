#include <UnitTest++.h>
#include <cstdlib>

#include "ps/sfx/system.hh"
#include "ps/sfx/source.hh"
#include "ps/sfx/clip.hh"
#include "ps/sfx/stream.hh"

using namespace Ps;
using namespace Ps::Sfx;

bool slow = false;

TEST(ClipCopy)
{
  System system;
  Clip a("cannon.ogg");
  Clip b(a);
  Clip* c = b.clone();
  delete c;
}

TEST(StreamCopy)
{
  System system;
  Stream a("color.ogg");
  Stream b(&a);
  Stream* c = a.clone();
  delete c;
}

TEST(PlayClipWait)
{
  System system;
  Source src(Clip("cannon.ogg"));
  src.play();

  if (slow) {
    while (src.playing())
      ;
  }
}

TEST(PlayClipNoWait)
{
  System system;
  Source src(Clip("cannon.ogg"));
  src.play();
}

TEST(PlayStreamWait)
{
  System system;
  Source src(Stream("color.ogg"));
  src.play();
  src.set_loop(false);
  system.add_source(&src);

  if (slow) {
    D.log("while src.playing...");
    while (src.update()) {
      ;
    }
  }
}

TEST(TooManyVoices)
{
  System system;
  std::vector<Source*> sources;
  for (size_t i = 0; i != 100; i++) {
    Source* s = new Source(Clip("cannon.ogg"));
    s->play();
    system.add_source(s);
    sources.push_back(s);
  }

  if (slow) {
    while (system.update())
      ;
  }

  foreach (it, sources)
    delete *it;
}

int main()
{
  slow = !!getenv("INTERACTIVE");
  return UnitTest::RunAllTests();
}

