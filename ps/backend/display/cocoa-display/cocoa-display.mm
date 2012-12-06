#ifdef PS_DISPLAY_COCOA

#include "cocoa-display.hh"

#include "ps-view.hh"
#include "ps-window.hh"

#include <ps/core/main-loop.hh>
#include <ps/core/application.hh>



#include <string>
#include <Cocoa/Cocoa.h>

#include <mach/mach_time.h>


namespace Ps {
  namespace Backend {

    struct CocoaDisplay::Impl {
      Impl(CocoaDisplay* inst)
        : inst(inst) {}

      CocoaDisplay*      inst            = nullptr;
      NSAutoreleasePool* autoreleasepool = nullptr;
      NSRunLoop*         runloop         = nullptr;
      PsWindow*          window          = nullptr;
      PsView*            view            = nullptr;

      uint64_t           start_time      = 0;
      Float              time_mult       = 0.0;
    };
  }
}


@interface CocoaDisplayImpl : NSObject
{
@public
  Ps::Backend::CocoaDisplay*       display;
  Ps::Backend::CocoaDisplay::Impl* impl;
};

- (void) fired:(id) sender;

@end


@implementation CocoaDisplayImpl

- (void) fired: (NSTimer*) timer
{
  NSAutoreleasePool* arp = [[NSAutoreleasePool alloc] init];
  ::Ps::MainLoop::instance()->post_iteration(impl->inst->time());
  [arp drain];
}

@end


@interface PsAppDelegate: NSObject <NSApplicationDelegate>
@end

@implementation PsAppDelegate
@end

namespace Ps {
  namespace Backend {

    CocoaDisplay::CocoaDisplay()
      :impl(new Impl(this))
    {
      [NSApplication sharedApplication];

      id delegate = [[NSClassFromString(@"PsAppDelegate") alloc] init];
      if (delegate) {
        assert([delegate isKindOfClass: PsAppDelegate.class]);
        [NSApp setDelegate: delegate];
      }

      impl->autoreleasepool = [[NSAutoreleasePool alloc] init];

      [NSApp setActivationPolicy: NSApplicationActivationPolicyRegular];
      impl->view = [[PsView alloc] initWithFrame: NSMakeRect(0, 0, 320, 480)];
      impl->window = [[PsWindow alloc] initWithFrame:[impl->view frame]];

      [impl->window center];
      [impl->window setContentView: impl->view];
      [impl->window makeKeyAndOrderFront: nil];
      [impl->window makeMainWindow];
      [[impl->view openGLContext] makeCurrentContext];
      
      [NSApp activateIgnoringOtherApps: YES];

      /* time book-keeping, thanks glfw */
      mach_timebase_info_data_t timebase_info;
      mach_timebase_info(&timebase_info);
      impl->time_mult = (Float) timebase_info.numer / (timebase_info.denom * 1.0e9);
      impl->start_time = mach_absolute_time();

      [impl->window retain];
    }

    std::string CocoaDisplay::name() const
    {
      return "CocoaDisplay";
    }

    void CocoaDisplay::shutdown()
    {
      static bool called = false;
      assert(called == false);
      called = true;
      [NSApp terminate:0];
    }
    

    void CocoaDisplay::swap_buffers()
    {
      [[impl->view openGLContext] flushBuffer];
    }

    Float CocoaDisplay::refresh_rate() const
    {
      return 1.0/60.0;
    }

    void CocoaDisplay::set_caption(const std::string& s)
    {
      [impl->window setTitle: [NSString stringWithUTF8String:s.c_str()]];
    }


    void CocoaDisplay::set_window_size(int w, int h)
    {
      [impl->window setContentSize:NSMakeSize(w, h)];
    }

    void CocoaDisplay::window_size(int* x, int* y) const
    {
      NSRect r = [impl->window contentRectForFrameRect: [impl->window frame]];
      *x = r.size.width;
      *y = r.size.height;
    }

    bool CocoaDisplay::visible() const
    {
      return [impl->window isVisible];
    }

    Float CocoaDisplay::time() const
    {
      return (mach_absolute_time() - impl->start_time) * impl->time_mult;
    }


    void CocoaDisplay::main()
    {
      if (resize_cb) {
        resize_cb(320, 480);
      }

      CocoaDisplayImpl* recv = [[CocoaDisplayImpl alloc] init];
      recv->impl = impl;
      recv->display = this;

      NSTimer* render_timer = [NSTimer timerWithTimeInterval: 1.0/60.0
                                                      target: recv
                                                    selector: @selector(fired:)
                                                    userInfo: nil
                                                     repeats: YES];
      NSRunLoop* loop = [NSRunLoop currentRunLoop];
      [loop addTimer: render_timer forMode: NSDefaultRunLoopMode];
      Application::instance()->post_ready();
      [NSApp run];
    }

  }
}

#endif
