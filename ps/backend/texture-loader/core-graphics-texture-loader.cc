#ifdef PS_TEXTURE_LOADER_CORE_GRAPHICS

#include "core-graphics-texture-loader.hh"

#include <ps/canvas/canvas.hh>

#include <cassert>
#include <cstdint>
#include <vector>
#include <CoreGraphics/CoreGraphics.h>

namespace Ps {
  namespace Backend {

    std::string CoreGraphicsTextureLoader::name() const
    {
      return "CoreGraphicsTextureLoader";
    }

    bool CoreGraphicsTextureLoader::can_handle(const std::string& file) const
    {
      if (file.rfind(".png") == file.size() - 4) {
        return true;
      } else {
        return false;
      }
    }

    void CoreGraphicsTextureLoader::load(const std::string& file,
                                         void* user_data,
                                         const Size& size_)
    {
      Size size(size_);

      if (size != size.ceil()) {
        D.warn("CoreGraphicsTextureLoader: rounding size to integer components");
        size = size.ceil();
      }

      CGColorSpaceRef colorspace = CGColorSpaceCreateDeviceRGB();
      CGDataProviderRef data_provider = CGDataProviderCreateWithFilename(file.c_str());
      CGImageRef image = CGImageCreateWithPNGDataProvider(data_provider,
                                                          NULL, false, kCGRenderingIntentDefault);
      CGDataProviderRelease(data_provider);

      if (image == 0) {
        CGColorSpaceRelease(colorspace);
        emit(TextureLoadFailEvent(user_data));
        return;
      }

      Size loaded_size(CGImageGetWidth(image), CGImageGetHeight(image));
      if (size == Size::zero()) {
        size = loaded_size;
      }

      std::vector<uint32_t> backing_store(size.area());
      CGContextRef context = CGBitmapContextCreate(&backing_store[0],
                                                   size.width(),
                                                   size.height(),
                                                   8, 4 * size.width(),
                                                   colorspace,
                                                   kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big);
      CGContextClearRect(context, CGRectMake(0, 0, size.width(), size.height()));
      CGContextDrawImage(context, CGRectMake(0, 0, size.width(), size.height()), image);

      CGColorSpaceRelease(colorspace);
      CGImageRelease(image);
      CGContextRelease(context);


      Canvas surface((unsigned char*) &backing_store[0],
                     size, 4 * size.width(),
                     Canvas::FORMAT_ARGB8888);

      emit(TextureLoadEvent(TextureInfo(&surface, loaded_size), user_data));      
    }
    
  }
}

#endif
