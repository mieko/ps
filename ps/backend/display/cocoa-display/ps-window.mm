#ifdef PS_DISPLAY_COCOA

#include "ps-window.hh"
#include "cocoa-display.hh"

#include <ps/core/application.hh>

@implementation PsWindow

- (id) initWithFrame:(NSRect) frame
{
  int stylemask = NSTitledWindowMask | NSClosableWindowMask | NSResizableWindowMask;

  [super initWithContentRect: frame
                  styleMask: stylemask
                    backing: NSBackingStoreBuffered
                      defer: NO];

  [self setAcceptsMouseMovedEvents: YES];
  [self setOpaque: YES];
  [self setDelegate: self];

  return self;
}

-(BOOL) acceptsFirstResponder
{
  return YES;
}

- (BOOL) canBecomeKeyWindow
{
  return YES;
}

- (BOOL) canBecomeMainWindow
{
  return YES;
}

- (void) windowWillClose:(NSNotification*) notification
{
  if (!::Ps::Application::instance()->quit_requested())
    ::Ps::Application::instance()->post_quit();
}

- (void) windowDidResize:(NSNotification *)notification
{
  Ps::Backend::Display::resize_callback* cb
    = Ps::Application::instance()->display()->get_resize_callback();

  NSRect r = [self contentRectForFrameRect:[self frame]];
  (*cb)(r.size.width, r.size.height);
}

@end

#endif
