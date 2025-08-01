#ifdef PS_TEXT_RENDER_CORE_TEXT

#ifndef PS_BACKEND_CORETEXT_TEXT_RENDER_HH
#define PS_BACKEND_CORETEXT_TEXT_RENDER_HH

#include "text-render.hh"

namespace Ps {
  namespace Backend {

    class CoreTextTextRender: public ::Ps::TextRender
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
