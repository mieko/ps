#ifdef PS_DISPLAY_GLFW

#ifndef PS_BACKEND_DISPLAY_GLFW_DISPLAY_HH
#define PS_BACKEND_DISPLAY_GLFW_DISPLAY_HH

#include <ps/backend/display/display.hh>

/* GlfwDisplay is the original backend.  It's still the best for desktop 
 * applications.  It provides keyboard, mouse, and display.
 */

namespace Ps {
  namespace Backend {

    class GlfwDisplay: public Display
    {
    public:
      GlfwDisplay();
      virtual ~GlfwDisplay();

    public:
      virtual std::string name() const override;
      virtual void        shutdown() override;

      virtual void        swap_buffers() override;
      virtual Float       refresh_rate() const override;

      virtual void        set_caption(const std::string&) override;

      virtual void        set_window_size(int w, int h) override;
      virtual void        window_size(int* x, int* y) const override;

      virtual bool        visible() const override;

      virtual Float       time() const override;

      virtual void        main() override;

    private:
      struct Impl;
      Impl*  impl;
    };
  }
}

#endif

#endif