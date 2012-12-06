#ifndef PS_SG_RENDER_TEXTURE_HH
#define PS_SG_RENDER_TEXTURE_HH

#include "texture.hh"

namespace Ps {
  namespace Sg {

    class RenderTexture: public Texture
    {
    public:
      ps_sg_actor(RenderTexture, Texture, "Ps::Sg::RenderTexture");

    public:
      RenderTexture(Actor* parent, const Rect& geometry);
      ~RenderTexture();

    public:
      virtual void paint() override;
      virtual void set_geometry(const Rect&) override;

    private:
      struct Impl;
      Impl* impl;
    };

  }
}

#endif
