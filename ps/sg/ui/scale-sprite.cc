#include "scale-sprite.hh"

#include <ps/backend/gl.hh>
#include <ps/backend/mesh.hh>

#include "../texture.hh"
#include "../shader.hh"

namespace Ps {
  namespace Sg {

    struct ScaleSprite::Impl
    {
      Impl(ScaleSprite* inst)
        : inst(inst) {}

      void render();
      void set_dirty(const char* reason);

      ScaleSprite* inst      = 0;
      Texture*     texture   = 0;
      Inset        inset     = Inset(Vec2::zero(), Vec2::zero());

      bool         dirty     = true;
      Gl::Mesh     mesh;
    };

    void ScaleSprite::Impl::set_dirty(const char *reason)
    {
      this->dirty = true;
    }

    void ScaleSprite::Impl::render()
    {
      Color c   = Color::white().alpha_multiply(inst->opacity());
      Size  as  = inst->size();
      Size  ts  = texture->size();
      Vec2& tl  = inset.tl;
      Vec2& br  = inset.br;

      /* As we have to walk through the vertices afterwards anyway to map 
       * texcoords to 0..1, we use these markers to mark our degenerates.
       * The post-processing works it out.
       */
      Gl::t2f_c4f_v2f DEGEN_NEXT(Vec2(+INFINITY, +INFINITY), c, Vec2::zero());
      Gl::t2f_c4f_v2f DEGEN_PREV(Vec2(-INFINITY, -INFINITY), c, Vec2::zero());

      /* Each square is drawn "backwards N", the entire object is drawn 
       * left-to-right, top to bottom, with degenerates between rows.
       */
      Gl::t2f_c4f_v2f verts[] = {
        /* top-left */
        DEGEN_NEXT,
        Gl::t2f_c4f_v2f(Vec2(0, 0),                     c, Vec2(0, 0)),
        Gl::t2f_c4f_v2f(Vec2(0, tl.y),                  c, Vec2(0, tl.y)),
        Gl::t2f_c4f_v2f(Vec2(tl.x, 0),                  c, Vec2(tl.x, 0)),
        Gl::t2f_c4f_v2f(Vec2(tl.x, tl.y),               c, Vec2(tl.x, tl.y)),

        /* top-center */
        Gl::t2f_c4f_v2f(Vec2(ts.w - br.x, 0),           c, Vec2(as.w - br.x, 0)),
        Gl::t2f_c4f_v2f(Vec2(ts.w - br.x, tl.y),        c, Vec2(as.w - br.x, tl.y)),

        /* top-right */
        Gl::t2f_c4f_v2f(Vec2(ts.w, 0),                  c, Vec2(as.w, 0)),
        Gl::t2f_c4f_v2f(Vec2(ts.w, tl.y),               c, Vec2(as.w, tl.y)),
        DEGEN_PREV,

        /* center-left */
        DEGEN_NEXT,
        Gl::t2f_c4f_v2f(Vec2(0, tl.y),                  c, Vec2(0, tl.y)),
        Gl::t2f_c4f_v2f(Vec2(0, ts.h - br.y),           c, Vec2(0, as.h - br.y)),
        Gl::t2f_c4f_v2f(Vec2(tl.x, tl.y),               c, Vec2(tl.x, tl.y)),
        Gl::t2f_c4f_v2f(Vec2(tl.x, ts.h - br.y),        c, Vec2(tl.x, as.h - br.y)),

        /* whoopi square */
        Gl::t2f_c4f_v2f(Vec2(ts.w - br.x, tl.y),        c, Vec2(as.w - br.x, tl.y)),
        Gl::t2f_c4f_v2f(Vec2(ts.w - br.x, ts.h - br.y), c, Vec2(as.w - br.x, as.h - br.y)),

        /* center-right */
        Gl::t2f_c4f_v2f(Vec2(ts.w, tl.y),               c, Vec2(as.w, tl.y)),
        Gl::t2f_c4f_v2f(Vec2(ts.w, ts.h - br.y),        c, Vec2(as.w, as.h-br.y)),
        DEGEN_PREV,

        /* bottom-left */
        DEGEN_NEXT,
        Gl::t2f_c4f_v2f(Vec2(0, ts.h - br.y),           c, Vec2(0, as.h - br.y)),
        Gl::t2f_c4f_v2f(Vec2(0, ts.h),                  c, Vec2(0, as.h)),
        Gl::t2f_c4f_v2f(Vec2(tl.x, ts.h - br.y),        c, Vec2(tl.x, as.h - br.y)),
        Gl::t2f_c4f_v2f(Vec2(tl.x, ts.h),               c, Vec2(tl.x, as.h)),

        /* bottom-center */
        Gl::t2f_c4f_v2f(Vec2(ts.w - br.x, ts.h - br.y), c, Vec2(as.w - br.x, as.h - br.y)),
        Gl::t2f_c4f_v2f(Vec2(ts.w - br.x, ts.h),        c, Vec2(as.w-br.x, as.h)),

        /* bottom-right */
        Gl::t2f_c4f_v2f(Vec2(ts.w, ts.h - br.y),        c, Vec2(as.w, as.h-br.y)),
        Gl::t2f_c4f_v2f(Vec2(ts.w, ts.h),               c, Vec2(as.w, as.h)),
        DEGEN_PREV
      };

      size_t num_verts = sizeof(verts) / sizeof(*verts);

      /* convert hard texture coordinates to 0..1 ranges */
      Float mx = 1.0 / ts.width();
      Float my = 1.0 / ts.height();
      for (size_t i = 0; i != num_verts; ++i) {
        Gl::t2f_c4f_v2f& v = verts[i];
        if (v.s == DEGEN_NEXT.s) {
          v = verts[i+1];
        } else if (v.s == DEGEN_PREV.s) {
          v = verts[i-1];
          /* We can't re-multiply */
          continue;
        }
        v.s *= mx;
        v.t *= my;
      }

      mesh.submit(num_verts, verts);
      dirty = false;
    }

    ScaleSprite::ScaleSprite(Actor* parent,
                             Rect geometry,
                             const std::string& file,
                             Inset inset)
      : Actor(parent, geometry), impl(new Impl(this))
    {
      impl->texture = new Texture(0, file);
      impl->inset   = inset;

      set_shader(Shader::t4f_c4f_v2f());
    }

    void ScaleSprite::bind_shader(const Ps::Matrix4& mvp) const
    {
      Actor::bind_shader(mvp);
      shader().bind_texture(*impl->texture);
    }

    ScaleSprite::~ScaleSprite()
    {
      delete impl->texture;
      delete impl;
    }

    void ScaleSprite::set_inset(Inset inset)
    {
      impl->inset = inset;
      impl->set_dirty("inset");
    }

    Inset ScaleSprite::inset() const
    {
      return impl->inset;
    }

    Rect ScaleSprite::content_rect() const
    {
      return impl->inset.to_rect(geometry());
    }

    void ScaleSprite::set_content_size(const Size& sz)
    {
      Size iset = minimum_size();
      set_size(Size(sz.w + iset.w, sz.h + iset.h));
    }

    Size ScaleSprite::content_size() const
    {
      return Size(content_rect());
    }


    Size ScaleSprite::minimum_size() const
    {
      return Size(impl->inset.tl.x + impl->inset.br.x,
                  impl->inset.tl.y + impl->inset.br.y);
    }

    void ScaleSprite::set_geometry(const Ps::Rect &r)
    {
      if (Size(r) != size()) {
        impl->set_dirty("size");
      }
      Actor::set_geometry(r);
    }

    void ScaleSprite::set_opacity(Float f)
    {
      impl->set_dirty("opacity");
      Actor::set_opacity(f);
    }

    void ScaleSprite::paint()
    {
      if (impl->dirty) {
        impl->render();
      }
      impl->mesh.draw();
    }

  }
}