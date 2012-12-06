#include "al.hh"


namespace Ps {
  namespace Sfx {

    std::string al_error_string(ALenum error)
    {
      switch (error) {
        case AL_NO_ERROR:          return "no error";
        case AL_INVALID_NAME:      return "invalid name";
        case AL_INVALID_ENUM:      return "invalid enum";
        case AL_INVALID_VALUE:     return "invalid value";
        case AL_INVALID_OPERATION: return "invalid operation";
        case AL_OUT_OF_MEMORY:     return "out of memory";
        default:                   return "unknown";
      }
    }

    void assert_al_error(bool always_print)
    {
      ALenum error = alGetError();
      if (always_print || error != AL_NO_ERROR) {
        D.error("openal: %", al_error_string(error));
      }
    }

  }
}
