#include "application.hh"

#include <ps/core/clock.hh>
#include <ps/backend/display/display.hh>
#include <ps/backend/text-render/text-render.hh>
#include <ps/backend/texture-loader/texture-loader.hh>

#include <ps/sg/screen.hh>
#include <ps/sfx/system.hh>
#include <ps/asset/resolver.hh>
#include <ps/asset/cache.hh>

#include <ps/canvas/pen.hh>

#include PS_DISPLAY_FILE
#include PS_TEXT_RENDER_FILE
#include PS_TEXTURE_LOADER_FILE

namespace Ps {

  Application* app(0);

  struct Application::Impl
  {
    Impl(Application* inst)
      : inst(inst)
    {
      ;
    }

    Application* inst                      = nullptr;

    Clock*                  clock          = nullptr;
    Backend::Display*       display        = nullptr;
    Backend::TextureLoader* texture_loader = nullptr;
    Backend::TextRender*    text_render    = nullptr;
    Sg::Screen*             screen         = nullptr;
    Sfx::System*            sfx            = nullptr;
    Asset::Resolver*        asset          = nullptr;
    Asset::Cache*           cache          = nullptr;

    bool                    initialized    = false;
    bool                    quit_requested = false;
  };


  Application::Application(int argc, char* argv[])
    : impl(new Impl(this))
  {
    assert(app == 0);
    app                  = this;
    impl->clock          = Clock::instance();
    impl->display        = new PS_DISPLAY();
    impl->text_render    = new PS_TEXT_RENDER();
    impl->texture_loader = new PS_TEXTURE_LOADER();
    impl->sfx            = new Sfx::System();
    impl->asset          = new Asset::Resolver();
    impl->cache          = new Asset::Cache();

    D.log("Ps *FANTASTIC*:",
          impl->display->name(),
          impl->text_render->name(),
          impl->texture_loader->name(),
          Pen::name());
  }

  Application::~Application()
  {
    delete impl;
  }

  Application* Application::instance()
  {
    assert(app != nullptr);
    return app;
  }


  Backend::TextureLoader* Application::texture_loader() const
  {
    return impl->texture_loader;
  }

  Backend::TextRender* Application::text_render() const
  {
    return impl->text_render;
  }

  Backend::Display* Application::display() const
  {
    return impl->display;
  }

  Clock* Application::clock() const
  {
    return impl->clock;
  }


  Sg::Screen* Application::screen() const
  {
    return impl->screen;
  }

  Sfx::System* Application::sound() const
  {
    return impl->sfx;
  }

  Asset::Resolver* Application::assets() const
  {
    return impl->asset;
  }


  Asset::Cache* Application::cache() const
  {
    return impl->cache;
  }

  int Application::main()
  {
    display()->main();
    return 0;
  }

  void Application::ready()
  {
    ;
  }

  void Application::post_ready()
  {
    impl->initialized = true;
    impl->screen      = new Sg::Screen();
    ready();
  }

  bool Application::quit_requested() const
  {
    return impl->quit_requested;
  }

  void Application::post_quit()
  {
    impl->quit_requested = true;    
    display()->shutdown();
  }
  
}