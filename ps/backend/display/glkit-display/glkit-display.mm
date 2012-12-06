#ifdef PS_DISPLAY_GLKIT

#include "glkit-display.hh"

#include <ps/core/clock.hh>
#include <ps/core/application.hh>
#include <ps/input/touch.hh>

#include <string>

#include <UIKit/UIKit.h>
#include <GLKit/GLKit.h>
#include <OpenGLES/EAGL.h>
#include <OpenGLES/EAGLDrawable.h>
#include <QuartzCore/QuartzCore.h>

#include "AppDelegate.h"

namespace Ps {
  namespace Backend {

    struct GlkitDisplay::Impl
    {
      Impl(GlkitDisplay* inst);

    public:
      GlkitDisplay*      inst            = nullptr;
      UIWindow*          window          = nullptr;
      GLKView*           view            = nullptr;
      GLKViewController* view_controller = nullptr;
      Float              start_time      = 0.0f;
    };

    GlkitDisplay::Impl::Impl(GlkitDisplay* inst)
      : inst(inst)
    {
      ;
    }

  }
}


@interface PsAppDelegate : UIResponder <UIApplicationDelegate,
                                        GLKViewDelegate,
                                        GLKViewControllerDelegate>
  @property (strong, nonatomic) UIWindow*            window;
  @property (strong, nonatomic) GLKView*             view;
  @property (nonatomic) ::Ps::Backend::GlkitDisplay* ps_display;
@end


@implementation PsAppDelegate
- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)launchOptions
{
  self.window = [[[UIWindow alloc] initWithFrame: [[UIScreen mainScreen] bounds]] autorelease];
  self.window.backgroundColor = [UIColor whiteColor];
  [self.window makeKeyAndVisible];

  EAGLContext* context = [[[EAGLContext alloc]
                           initWithAPI:kEAGLRenderingAPIOpenGLES2] autorelease];
  GLKView* view = [[GLKView alloc] initWithFrame: [[UIScreen mainScreen] bounds]
                                         context: context];
  view.delegate = self;
  view.enableSetNeedsDisplay = NO;
  view.multipleTouchEnabled = YES;
  view.drawableDepthFormat = GLKViewDrawableDepthFormat16;
  view.drawableStencilFormat = GLKViewDrawableStencilFormat8;

  GLKViewController* vc = [[GLKViewController alloc] initWithNibName: nil
                                                              bundle: nil];
  vc.view = view;
  vc.delegate = self;
  self.window.rootViewController = vc;
  [self.window makeKeyAndVisible];

  self.ps_display = (Ps::Backend::GlkitDisplay*) Ps::Application::instance()->display();
  self.ps_display->impl->window = self.window;
  self.ps_display->impl->view = self.view;
  self.ps_display->impl->view_controller = vc;

  [EAGLContext setCurrentContext: context];

  /* Depth/stencil buffer */

  Ps::app->post_ready();

  return YES;
}

- (void) glkView:(GLKView *)view drawInRect:(CGRect)rect
{
}


- (void) glkViewControllerUpdate:(GLKViewController *)controller
{
//  float t = [displayLink timestamp] - self.ps_display->impl->start_time;
  float t = CACurrentMediaTime() - self.ps_display->impl->start_time;
  NSAutoreleasePool* arp = [[NSAutoreleasePool alloc] init];
  ::Ps::Clock::instance()->post_iteration(t);
  [arp drain];
}

- (void) touchesBegan:(NSSet *)touches withEvent:(UIEvent *)event
{
  for (UITouch* t in touches) {
    CGPoint pt = [t locationInView: self.view];
    Ps::TouchScreen::instance()->post_touch_start(t, Ps::Point(pt.x, pt.y));
  }
}

- (void) touchesEnded:(NSSet *)touches withEvent:(UIEvent *)event
{
  for (UITouch* t in touches) {
    CGPoint pt = [t locationInView: self.view];
    Ps::TouchScreen::instance()->post_touch_end(t, Ps::Point(pt.x, pt.y));
  }
}

- (void) touchesCancelled:(NSSet *)touches withEvent:(UIEvent *)event
{
  for (UITouch* t in touches) {
    CGPoint pt = [t locationInView: self.view];
    Ps::TouchScreen::instance()->post_touch_cancel(t, Ps::Point(pt.x, pt.y));
  }
}

- (void) touchesMoved:(NSSet *)touches withEvent:(UIEvent *)event
{
  for (UITouch* t in touches) {
    CGPoint p = [t locationInView: self.view];
    Ps::TouchScreen::instance()->post_touch_motion(t, Ps::Point(p.x, p.y));
  }
}

@end

namespace Ps {
  namespace Backend {

    GlkitDisplay::GlkitDisplay()
      :impl(new Impl(this))
    {
      /* thank you, GLFW */      
      impl->start_time = CACurrentMediaTime();
      [UIApplication sharedApplication];
    }

    GlkitDisplay::~GlkitDisplay()
    {
      ;
    }

    std::string GlkitDisplay::name() const
    {
      return "GlkitDisplay";
    }

    void GlkitDisplay::shutdown()
    {
      static bool called = false;
      assert(called == false);
      called = true;
    }


    void GlkitDisplay::swap_buffers()
    {
      ;
    }

    Float GlkitDisplay::refresh_rate() const
    {
      return 1.0/60.0;
    }

    void GlkitDisplay::set_caption(const std::string& s)
    {
      ;
    }

    void GlkitDisplay::set_window_size(int w, int h)
    {
      ;
    }

    void GlkitDisplay::window_size(int* x, int* y) const
    {
      CGRect r = [impl->window frame];
      *x = r.size.width;
      *y = r.size.height;
    }

    bool GlkitDisplay::visible() const
    {
      return true;
    }

    Float GlkitDisplay::time() const
    {
      return CACurrentMediaTime() - impl->start_time;
    }


    void GlkitDisplay::main()
    {
      if (resize_cb) {
        resize_cb(320, 480);
      }

      @autoreleasepool {
        UIApplicationMain(0, 0, nil, NSStringFromClass([PsAppDelegate class]));
      }

    }
    
  }
}

#endif
