#ifdef PS_DISPLAY_COCOA

#ifndef PS_BACKEND_COCOA_BACKEND_HH
#define PS_BACKEND_COCOA_BACKEND_HH

#include <ps/backend/display/display.hh>

namespace Ps {
  namespace Backend {

    class CocoaDisplay: public Display
    {
    public:
      CocoaDisplay();

      virtual std::string  name() const override;

      virtual void         shutdown() override;

      virtual void         swap_buffers() override;
      virtual Float        refresh_rate() const override;

      virtual void         set_caption(const std::string&) override;

      virtual void         set_window_size(int w, int h) override;
      virtual void         window_size(int* x, int* y) const override;

      virtual bool         visible() const override;

      virtual Float        time() const override;
      
      virtual void         main() override;

    public:
      struct Impl;
      Impl* impl;
    };

  }
}

#endif

#endif