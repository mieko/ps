#ifdef PS_DISPLAY_COCOA

#ifndef PS_BACKEND_DISPLAY_COCOA_DISPLAY_PS_VIEW_HH
#define PS_BACKEND_DISPLAY_COCOA_DISPLAY_PS_VIEW_HH

#include <Cocoa/Cocoa.h>

@interface PsView: NSOpenGLView
{
  @private
    unsigned last_modifiers;
}

@end

#endif
#endif
