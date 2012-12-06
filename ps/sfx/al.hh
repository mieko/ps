#ifndef PS_SFX_AL_HH
#define PS_SFX_AL_HH

#include <string>

#if defined(__APPLE_CC__)
#  include <OpenAL/al.h>
#  include <OpenAL/alc.h>
#else
#  include <AL/al.h>
#  include <AL/alc.h>
#endif

namespace Ps {
  namespace Sfx {

    std::string  al_error_string(ALenum error);
    void         assert_al_error(bool always_print = false);

  }
}

#endif