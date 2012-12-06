#include "render-texture.hh"

#include <ps/backend/gl.hh>
#include <ps/canvas/canvas.hh>

namespace Ps {
  namespace Sg {

    struct RenderTexture::Impl
    {
      Impl(RenderTexture* inst);

      void init_fbo();

    public:
      RenderTexture* inst          = nullptr;

      GLuint         fbo           = 0;
      GLuint         depthrb       = 0;
      Canvas*        backing_store = nullptr;
    };

    RenderTexture::Impl::Impl(RenderTexture* inst)
      : inst(inst)
    {
      ;
    }


    RenderTexture::RenderTexture(Actor* parent, const Rect& geometry)
      : Texture(parent, geometry)
    {
      set_geometry(geometry);

      glGenFramebuffers(1, &impl->fbo);
      glBindFramebuffer(GL_FRAMEBUFFER, impl->fbo);

      impl->backing_store = new Canvas(this->geometry());
      upload_texture(impl->backing_store);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                             GL_TEXTURE_2D, handle(), 0);

      glGenRenderbuffers(1, &impl->depthrb);
      glBindRenderbuffer(GL_RENDERBUFFER, impl->depthrb);
      glRenderbufferStorage(GL_RENDERBUFFER, impl->depthrb,
                            impl->backing_store->size().width(),
                            impl->backing_store->size().height());
    }

    RenderTexture::~RenderTexture()
    {
      glDeleteFramebuffers(1, &impl->fbo);
      delete impl->backing_store;
      delete impl;
    }

    void RenderTexture::set_geometry(const Ps::Rect& r)
    {
      bool needs_realloc = Size(r) != size();
      Actor::set_geometry(r);
      if (needs_realloc) {
        delete impl->backing_store;
        impl->backing_store = new Canvas(Size());
        this->upload_texture(impl->backing_store);
      }
    }

    void RenderTexture::paint()
    {
      
    }

  }
}