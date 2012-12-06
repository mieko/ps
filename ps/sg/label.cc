#include "label.hh"

#include <ps/core/application.hh>
#include <ps/backend/text-render/text-render.hh>

namespace Ps {
  namespace Sg {

    struct Label::Impl: EventSink
    {
      Impl(Label* inst);

      void set_dirty(const char* why);
      void on_text_render(const Ps::Backend::TextRender::TextRenderEvent& ev);
      void render();

    public:
      Label*                         inst     = nullptr;
      bool                           autosize = true;
      bool                           dirty    = true;
      std::string                    text;
      Backend::TextLayoutDescription desc;
    };

    Label::Impl::Impl(Label* inst)
      : inst(inst)
    {
      ;
    }

    void Label::Impl::set_dirty(const char* why)
    {
      render();
    }

    void Label::Impl::on_text_render(const Ps::Backend::TextRender::TextRenderEvent& ev)
    {
      if (ev.user_data != inst) {
        return;
      }

      ev.sender()->disconnect(this);
      this->dirty = false;

      inst->set_size(ev.result.output_size);
      inst->set_surface_size(ev.result.output_size);
      inst->upload_texture(ev.result.surface);
    }

    void Label::Impl::render()
    {
      /* set_dirty here (vs' the end) allows the rest of the render process
       * to possibly invalidate the VBO/texture, for example, when we get
       * extents.*/
      Ps::app->text_render()->connect(this, &Impl::on_text_render);
      Ps::app->text_render()->render(text, desc, inst);
    }


    Label::Label(Actor* parent, const std::string& text)
     : Texture(parent), impl(new Impl(this))
    {
      set_text(text);

      impl->desc.bounds = Size::zero();
      set_autosize(true);
      impl->render();
    }

    Label::Label(Actor* parent, const Rect& rect, const std::string& text)
     : Texture(parent, rect), impl(new Impl(this))
    {
      set_text(text);

      impl->desc.bounds = Size(rect);
      if (rect.height() == 0) {
        set_autosize(true);
      }
      impl->render();
    }

    Label::~Label()
    {
      delete impl;
    }

    void Label::set_text(const std::string& s)
    {
      if (impl->text != s) {
        impl->text = s;
        impl->set_dirty("set_text");
      }
    }

    std::string Label::text() const
    {
      return impl->text;
    }

    void Label::set_font(const std::string& name)
    {
      if (impl->desc.font_name != name) {
        impl->desc.font_name = name;
        impl->set_dirty("set_font");
      }
    }

    std::string Label::font() const
    {
      return impl->desc.font_name;
    }

    void Label::set_font_size(Float sizepx)
    {
      if (impl->desc.font_size != sizepx) {
        impl->desc.font_size = sizepx;
        impl->set_dirty("set_font_size");
      }
    }

    Float Label::font_size() const
    {
      return impl->desc.font_size;
    }

    void Label::set_italic(bool b)
    {
      if (is_italic() != b) {
        impl->desc.font_style =  b ? Backend::FONT_STYLE_ITALIC :
                                     Backend::FONT_STYLE_NORMAL;
        impl->set_dirty("set_italic");
      }
    }

    bool Label::is_italic() const
    {
      return impl->desc.font_style == Backend::FONT_STYLE_ITALIC;
    }

    void Label::set_bold(bool b)
    {
      if (is_bold() != b) {
        impl->desc.font_weight = b ? Backend::FONT_WEIGHT_BOLD
                                   : Backend::FONT_WEIGHT_NORMAL;
        impl->set_dirty("set_bold");
      }
    }

    bool Label::is_bold() const
    {
      return impl->desc.font_weight == Backend::FONT_WEIGHT_BOLD;
    }

    void Label::set_color(const Color& c)
    {
      if (impl->desc.text_color != c) {
        impl->desc.text_color = c;
        impl->set_dirty("set_color");
      }
    }

    Color Label::color() const
    {
      return impl->desc.text_color;
    }

    void Label::paint()
    {
      Texture::paint();
    }

    void Label::set_autosize(bool b)
    {
      impl->autosize = b;
    }

    bool Label::autosize() const
    {
      return impl->autosize;
    }

  };
}