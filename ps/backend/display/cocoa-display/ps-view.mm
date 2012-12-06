#ifdef PS_DISPLAY_COCOA

#include "ps-view.hh"

#include <ps/input/keyboard.hh>
#include <ps/input/mouse.hh>

#include <cassert>


namespace {
  ::Ps::Keyboard::KeyCode translate_key(unsigned short k)
  {
    /* Real pretty, Apple. */
    switch (k) {
      case 36:  return Ps::Keyboard::ENTER;
      case 49:  return Ps::Keyboard::SPACE;
      case 123: return Ps::Keyboard::LEFT;
      case 124: return Ps::Keyboard::RIGHT;
      case 125: return Ps::Keyboard::DOWN;
      case 126: return Ps::Keyboard::UP;
      case 53:  return Ps::Keyboard::ESC;
      case 51:  return Ps::Keyboard::DELETE;
      case 117: return Ps::Keyboard::BACKSPACE;
    }

    Ps::Keyboard::KeyCode table[] = {
      'a', 's', 'd', 'f', 'h', 'g', 'z', 'x', 'c', 'v', 0, 'b', 'q', 'w', 'e',
      'r', 'y', 't', '1','2','3','4','6','5','=', '9','7', '-', '8', '0', ']',
      'o', 'u', '[', 'i', 'p', Ps::Keyboard::RETURN, 'l', 'j', '\'', 'k', ';',
      '\\', ',', '/', 'n', 'm', '.', Ps::Keyboard::TAB, Ps::Keyboard::SPACE, '`',
      Ps::Keyboard::BACKSPACE, 0, Ps::Keyboard::ESC, Ps::Keyboard::RCOMMAND,
      Ps::Keyboard::LCOMMAND, Ps::Keyboard::LSHIFT, 0, Ps::Keyboard::LALT,
      Ps::Keyboard::LCTRL, Ps::Keyboard::RSHIFT, Ps::Keyboard::RALT,
      Ps::Keyboard::RCTRL
    };

    if (k < sizeof(table) / sizeof(*table)) {
      return table[k];
    }
    return 0;
  }
}

@implementation PsView

-(id) initWithFrame:(NSRect)frameRect
{
  last_modifiers = 0;
  
  NSOpenGLPixelFormatAttribute attr[] = {
    NSOpenGLPFANoRecovery,
    NSOpenGLPFADoubleBuffer,
    NSOpenGLPFAAccelerated,    
    NSOpenGLPFAColorSize,      24,
    NSOpenGLPFAAlphaSize,       8,
//    NSOpenGLPFADepthSize,      16,
    0
  };

  NSOpenGLPixelFormat* pixel_format
    = [[NSOpenGLPixelFormat alloc] initWithAttributes: attr];
  assert(pixel_format != 0);
  
  self = [super initWithFrame: frameRect pixelFormat: pixel_format];

  [pixel_format release];

  GLint swapinterval = 1;
  [[self openGLContext] setValues: &swapinterval
                     forParameter: NSOpenGLCPSwapInterval];

  return self;
}

- (BOOL) isOpaque
{
  return YES;
}

- (BOOL) canBecomeKeyView
{
  return YES;
}

- (BOOL) acceptsFirstResponder
{
  return YES;
}

-(void) keyDown:(NSEvent *)theEvent
{
  Ps::Keyboard::KeyCode k = translate_key([theEvent keyCode]);
  if (k != 0) {
    Ps::Keyboard::instance()->post_key_press(k);
  }
}

-(void) keyUp:(NSEvent *)theEvent
{
  Ps::Keyboard::KeyCode k = translate_key([theEvent keyCode]);
  if (k != 0) {
    Ps::Keyboard::instance()->post_key_release(k);
  }
}

-(void) flagsChanged:(NSEvent *)theEvent
{
  unsigned flags = [theEvent modifierFlags] | NSDeviceIndependentModifierFlagsMask;
  bool press = flags > last_modifiers;

  Ps::Keyboard::KeyCode k = translate_key([theEvent keyCode]);
  last_modifiers = flags;
  
  if (k != 0) {
    if (press) {
      Ps::Keyboard::instance()->post_key_press(k);
    } else {
      Ps::Keyboard::instance()->post_key_release(k);
    }
  }
}

-(void) mouseDown:(NSEvent *)theEvent
{
  ::Ps::Mouse::instance()->post_press([theEvent buttonNumber] + 1);
}

-(void) mouseUp:(NSEvent *)theEvent
{
  ::Ps::Mouse::instance()->post_release([theEvent buttonNumber] + 1);
}

-(void) mouseDragged:(NSEvent *)theEvent
{
  float height = self.frame.size.height;
  CGPoint l = [theEvent locationInWindow];
  ::Ps::Mouse::instance()->post_motion(l.x, height - l.y);
}

-(void) rightMouseDown:(NSEvent *)theEvent
{
  [self mouseDown: theEvent];
}

-(void) rightMouseUp:(NSEvent *)theEvent
{
  [self mouseUp: theEvent];
}

- (void) rightMouseDragged:(NSEvent *)theEvent
{
  [self mouseDragged: theEvent];
}

- (void) otherMouseDown:(NSEvent *)theEvent
{
  [self mouseDown: theEvent];
}

- (void) otherMouseUp:(NSEvent *)theEvent
{
  [self mouseUp: theEvent];
}

- (void) otherMouseDragged:(NSEvent *)theEvent
{
  [self mouseDragged: theEvent];
}

- (void) mouseMoved:(NSEvent *)theEvent
{
  [self mouseDragged: theEvent];
}

- (void) scrollWheel:(NSEvent *)theEvent
{
  float y = [theEvent deltaY];
  float x = [theEvent deltaX];
  if (y != 0.0)
    ::Ps::Mouse::instance()->post_scroll(y);
  if (x != 0.0)
    ::Ps::Mouse::instance()->post_scroll_horizontal(x);
}
@end

#endif
