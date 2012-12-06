#ifdef PS_TEXTURE_LOADER_CAIRO

#include "cairo-texture-loader.hh"
#include <ps/canvas/canvas.hh>
#include <cairo/cairo.h>
#include <cassert>

namespace Ps {
  namespace Backend {

    std::string CairoTextureLoader::name() const
    {
      return "CairoTextureLoader";
    }

    bool CairoTextureLoader::can_handle(const std::string& file) const
    {
      if (file.rfind(".png") == file.size() - 4) {
        return true;
      } else {
        return false;
      }
    }

    void CairoTextureLoader::load(const std::string& file,
                                  void* user_data,
                                  const Size& size_)
    {
      Size size(size_);
  
      if (size != size.ceil()) {
        D.warn("CairoTextureLoader: rounding size to integer components");
        size = size.ceil();
      }

      cairo_surface_t* s = cairo_image_surface_create_from_png(file.c_str());

      if (cairo_surface_status(s) != CAIRO_STATUS_SUCCESS) {
        cairo_surface_destroy(s);
        emit(TextureLoadFailEvent(user_data));
        return;
      }

      cairo_format_t format = cairo_image_surface_get_format(s);
      Size loaded_size(cairo_image_surface_get_width(s),
                       cairo_image_surface_get_height(s));

      if (size == Size::zero()) {
        size = loaded_size;
      }

      /* It just may happen that we can use it! */
      if (format == CAIRO_FORMAT_ARGB32 && size == loaded_size) {
        /* We're good! */
        ;
      } else {
        /* If not, we create a new surface and blit it with the proper size 
         * and format.  Swap it to s. */
        cairo_surface_t* tmp = cairo_image_surface_create(CAIRO_FORMAT_ARGB32,
                                                          size.w, size.h);
        cairo_t* cr = cairo_create(tmp);
        cairo_scale(cr, loaded_size.w / size.w, loaded_size.h / size.h);
        cairo_set_source_surface(cr, s, 0, 0);
        cairo_paint(cr);
        cairo_destroy(cr);
        cairo_surface_flush(tmp);
        cairo_surface_destroy(s);
        s = tmp;
      }

      assert(size == Size(cairo_image_surface_get_width(s),
                          cairo_image_surface_get_height(s)));

      Canvas surface(cairo_image_surface_get_data(s), size,
                     cairo_image_surface_get_stride(s),
                     Canvas::FORMAT_ARGB8888);

      TextureInfo info(&surface, loaded_size);
      emit(TextureLoadEvent(info, user_data));

      cairo_surface_destroy(s);
    }

  }
}
#endif