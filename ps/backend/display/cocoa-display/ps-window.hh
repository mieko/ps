#ifdef PS_DISPLAY_COCOA

#ifndef PS_BACKEND_DISPLAY_COCOA_DISPLAY_PS_WINDOW_HH
#define PS_BACKEND_DISPLAY_COCOA_DISPLAY_PS_WINDOW_HH

#include <Cocoa/Cocoa.h>

@interface PsWindow: NSWindow<NSWindowDelegate>
{
}

- (id) initWithFrame:(NSRect) frame;

@end

#endif

#endif