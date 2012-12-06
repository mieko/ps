#ifndef PS_BACKEND_TEXT_RENDER_HH
#define PS_BACKEND_TEXT_RENDER_HH

#include <ps/geom/polygon.hh>
#include <ps/geom/color.hh>
#include <ps/geom/size.hh>
#include <ps/canvas/canvas.hh>

namespace Ps {
  namespace Backend {
    
    enum FontWeight {
      FONT_WEIGHT_LIGHT,
      FONT_WEIGHT_NORMAL,
      FONT_WEIGHT_BOLD
    };

    enum FontStyle {
      FONT_STYLE_NORMAL,
      FONT_STYLE_ITALIC,
      FONT_STYLE_OBLIQUE
    };

    enum TextAlignment {
      TEXT_ALIGN_NATURAL,
      TEXT_ALIGN_LEFT,
      TEXT_ALIGN_RIGHT,
      TEXT_ALIGN_CENTER,
      TEXT_ALIGN_JUSTIFY
    };


    enum TextOverflow {
      TEXT_OVERFLOW_CLIP,
      TEXT_OVERFLOW_GROW
    };
    

    class TextLayoutDescription
    {
    public:
      /* Bounds is interpreted like so:
       *  Bounds::zero():  Render a single line, automatically grow width.
       *  w > 0, h = 0:    Render text, line-breaking at width, automatically
       *                   grow height.
       *  w > 0, h > 0:    Render to this box, word-wrapping at w, height 
       *                   exceeding h is clipped.
       */
      Size               bounds;

      std::string        font_name;
      Float              font_size;
      FontWeight         font_weight;
      FontStyle          font_style;

      TextAlignment      text_alignment;
      Color              text_color;

      TextLayoutDescription()
       : font_name("ArialMT"), font_size(12), font_weight(FONT_WEIGHT_NORMAL),
         font_style(FONT_STYLE_NORMAL),
         text_alignment(TEXT_ALIGN_NATURAL),
         text_color(Color::black()) {}
    };

    class TextRenderResult
    {
    public:
      Canvas* surface;
      Size    output_size;     /* the size you want to autoresize to based
                                * input bounds auto-grow. */

      TextRenderResult(Canvas* surface, const Size& output_size)
        : surface(surface), output_size(output_size)
      {
        ;
      }

    };


    class TextRender: public EventSource
    {
    public:
      ps_event(TextRenderEvent,
               const TextRenderResult&, result,
               void*, user_data);
      
      ps_event(TextRenderFailEvent,
               void*, user_data);

    public:
      virtual std::string name() const = 0;
      virtual bool        render(const std::string& text,
                                 const TextLayoutDescription& layout,
                                 void* user_data) const = 0;
    };

  }
}

#endif
