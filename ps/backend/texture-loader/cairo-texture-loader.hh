#ifdef PS_TEXTURE_LOADER_CAIRO

#ifndef PS_BACKEND_CAIRO_TEXTURE_LOADER_HH
#define PS_BACKEND_CAIRO_TEXTURE_LOADER_HH

#include "texture-loader.hh"

namespace Ps {
  namespace Backend {
    
    class CairoTextureLoader: public ::Ps::TextureLoader
    {
    public:
      virtual std::string  name() const override;
      virtual bool         can_handle(const std::string& file) const override;

      virtual void         load(const std::string& file,
                                void* user_info,
                                const Size& size = Size()) override;
    };

  }
}

#endif

#endif
