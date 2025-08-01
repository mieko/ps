#ifdef PS_TEXTURE_LOADER_CORE_GRAPHICS

#ifndef PS_BACKEND_CORE_GRAPHICS_TEXTURE_LOADER_HH
#define PS_BACKEND_CORE_GRAPHICS_TEXTURE_LOADER_HH

#include "texture-loader.hh"

namespace Ps {
  namespace Backend {

    class CoreGraphicsTextureLoader: public ::Ps::TextureLoader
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