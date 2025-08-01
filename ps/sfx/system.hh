#ifndef PS_SG_SFX_SYSTEM_HH
#define PS_SG_SFX_SYSTEM_HH

#include <stdexcept>
#include <string>

namespace Ps {
  class MainLoop;

  namespace Sfx {

    class Buffer;
    class Source;

    class DeviceError;

    class System
    {
    public:
      static System* instance();


      System(Float scale = 1.0f);
      virtual ~System();

      void add_source(Source* src);
      void remove_source(Source* src);

      void request_voice(Source* src);
      void release_voice(Source* src);

      bool update();

    private:
      System(const System&) = delete;
      System& operator=(const System&) = delete;

    private:
      struct Impl;
      Impl*  impl;
    };


    class DeviceError: public ::std::runtime_error
    {
    public:
      DeviceError(const std::string& s)
       : std::runtime_error(s) {}
    };

  }
}

#endif
