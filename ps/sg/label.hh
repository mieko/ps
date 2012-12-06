#ifndef PS_SG_LABEL_HH
#define PS_SG_LABEL_HH

#include "texture.hh"
#include <string>

namespace Ps {
  namespace Sg {

    class Label: public Texture
    {
    public:
      ps_sg_actor(Label, Texture, "Ps::Sg::Label");

      Label(Actor* parent, const std::string& text);
      Label(Actor* parent, const Rect& rect, const std::string& text);
      
      virtual ~Label();

      void          set_text(const std::string& s);
      std::string   text() const;

      void          set_font(const std::string& name);
      std::string   font() const;

      void          set_font_size(Float sizepx);
      Float         font_size() const;

      void          set_italic(bool b);
      bool          is_italic() const;

      void          set_bold(bool b);
      bool          is_bold() const;

      void          set_color(const Color&) override;
      Color         color() const override;

      void          set_autosize(bool b);
      bool          autosize() const;

      void          paint() override;
      
    private:
      struct Impl;
      Impl* impl;
    };
    
  }
}


#endif
