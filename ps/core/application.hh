#ifndef PS_CORE_APPLICATION_HH
#define PS_CORE_APPLICATION_HH

#include <ps/core/event.hh>

namespace Ps {
  class Clock;
  class Scheduler;

  namespace Sg {
    class Screen;
  }

  namespace Sfx {
    class System;
  }
  namespace Backend {
    class Display;
    class TextureLoader;
    class TextRender;
  }
  namespace Asset {
    class Resolver;
    class Cache;
  }
  
  class Application: public ::Ps::EventSource,
                     public ::Ps::EventSink
  {
  public:
                        Application(int argc, char* argv[]);
                        ~Application();
    static Application* instance();

  public:
    virtual int  main();
    virtual void ready();

  public:
    Backend::TextureLoader* texture_loader() const;
    Backend::TextRender*    text_render() const;
    Backend::Display*       display() const;
    Clock*                  clock() const;
    Sg::Screen*             screen() const;
    Sfx::System*            sound() const;
    Asset::Resolver*        assets() const;
    Asset::Cache*           cache() const;

  public:
    bool quit_requested() const;
    void post_quit();
    void post_ready();

  private:
    struct Impl;
    Impl*  impl;
  };

  extern Application* app;
}

#endif
