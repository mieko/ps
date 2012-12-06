#ifdef PS_TEXT_RENDER_CAIRO

#include "cairo-text-render.hh"

#include <algorithm>
#include <pango/pangocairo.h>

namespace Ps {
  namespace Backend {

    std::string CairoTextRender::name() const
    {
      return "CairoTextRender";
    }

    bool CairoTextRender::render(const std::string& text,
                                 const TextLayoutDescription& desc,
                                 void* user_data) const
    {
      Size bounds = desc.bounds.ceil();
      cairo_surface_t* surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32,
                                                            bounds.width(),
                                                            bounds.height());
      cairo_t* cr = cairo_create(surface);

      PangoLayout* layout = pango_cairo_create_layout(cr);
      pango_layout_set_text(layout, text.c_str(), text.size());

      PangoFontDescription* fdesc = pango_font_description_from_string(desc.font_name.c_str());

      pango_font_description_set_size(fdesc, desc.font_size * PANGO_SCALE);


      if (desc.bounds.width() > 0) {
        pango_layout_set_width(layout, desc.bounds.width() * PANGO_SCALE);
      }

      /* weight */
      PangoWeight weight = PANGO_WEIGHT_NORMAL;
      switch (desc.font_weight) {
        case FONT_WEIGHT_LIGHT:  weight = PANGO_WEIGHT_LIGHT;  break;
        case FONT_WEIGHT_NORMAL: weight = PANGO_WEIGHT_NORMAL; break;
        case FONT_WEIGHT_BOLD:   weight = PANGO_WEIGHT_BOLD;   break;
      }

      /* style */
      PangoStyle style = PANGO_STYLE_NORMAL;
      switch (desc.font_style) {
        case FONT_STYLE_ITALIC:  style = PANGO_STYLE_ITALIC;  break;
        case FONT_STYLE_NORMAL:  style = PANGO_STYLE_NORMAL;  break;
        case FONT_STYLE_OBLIQUE: style = PANGO_STYLE_OBLIQUE; break;
      };
      pango_font_description_set_style(fdesc, style);
      
      /* alignment */
      PangoAlignment alignment = PANGO_ALIGN_LEFT;
      switch (desc.text_alignment) {
        case TEXT_ALIGN_NATURAL:
        case TEXT_ALIGN_LEFT:    alignment = PANGO_ALIGN_LEFT;   break;
        case TEXT_ALIGN_RIGHT:   alignment = PANGO_ALIGN_RIGHT;  break;
        case TEXT_ALIGN_CENTER:  alignment = PANGO_ALIGN_CENTER; break;
        case TEXT_ALIGN_JUSTIFY: alignment = PANGO_ALIGN_CENTER; break;
      }
      pango_layout_set_alignment(layout, alignment);
      if (desc.text_alignment == TEXT_ALIGN_JUSTIFY) {
        pango_layout_set_justify(layout, true);
      }

      pango_layout_set_font_description(layout, fdesc);

      /* Possibly grow the surface to the pango extents */
      int extw, exth;
      pango_layout_get_pixel_size(layout, &extw, &exth);
      if (! (bounds.w > 0 && bounds.h > 0) && (extw > bounds.w || exth > bounds.h)) {

        bounds = Size(extw, exth);
        cairo_surface_destroy(surface);
        cairo_destroy(cr);

        surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32,
                                             bounds.w, bounds.h);
        cr = cairo_create(surface);
      }

      cairo_set_source_rgba(cr,
                            desc.text_color.r(),
                            desc.text_color.g(),
                            desc.text_color.b(),
                            desc.text_color.a());

      pango_cairo_update_layout(cr, layout);

      pango_cairo_show_layout(cr, layout);

      pango_font_description_free(fdesc);
      g_object_unref(layout);

      Size output_size(std::max(bounds.w, desc.bounds.w),
                       std::max(bounds.h, desc.bounds.h));

      Canvas s(cairo_image_surface_get_data(surface),
               bounds, cairo_image_surface_get_stride(surface),
               Canvas::FORMAT_ARGB8888);
      TextRenderResult result(&s, output_size);

      emit(TextRender::TextRenderEvent(result, user_data));

      cairo_destroy(cr);
      cairo_surface_destroy(surface);
      
      return true;
    }
    
  }
}

#endif