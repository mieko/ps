#ifdef PS_TEXT_RENDER_CAIRO

#ifndef PS_BACKEND_CAIRO_TEXT_RENDER_HH
#define PS_BACKEND_CAIRO_TEXT_RENDER_HH

/* This actually lays out with Pango+Cairo, but I was trying to keep the number
 * of config nouns small. */

#include "text-render.hh"

namespace Ps {
  namespace Backend {

    class CairoTextRender: public ::Ps::TextRender
    {
    public:
      std::string name() const override;
      bool        render(const std::string& text, const TextLayoutDescription& layout,
                         void* user_data) const override;
    };
    
  }
}

#endif

#endif