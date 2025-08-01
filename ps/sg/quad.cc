#include "quad.hh"

#include <ps/backend/gl.hh>
#include <ps/backend/mesh-ref.hh>
#include <ps/canvas/pen.hh>
#include <ps/sg/screen.hh>
#include <ps/backend/texture/texture-ref.hh>
#include <unistd.h>


namespace Ps {
  namespace Sg {

    struct Quad::Impl
    {
      Impl(Quad* inst);

      void set_dirty(const char*);
      void draw();
      void render();

    public:
      Quad*     inst  = nullptr;
      Color     color = Color::white();
      MeshRef   mesh;
      bool      dirty = true;
    };


    Quad::Impl::Impl(Quad* inst)
      : inst(inst)
    {
      ;
    }

    void Quad::Impl::set_dirty(const char*)
    {
      dirty = true;
    }

    void Quad::Impl::draw()
    {
      if (dirty) {
        render();
      }
      mesh.draw();
    }

    void Quad::Impl::render()
    {
      Rect rect(inst->size());
      Color c = inst->color().alpha_multiply(inst->combined_opacity());

      TextureRef white = TextureRef::white();
      Vec2 wc = white.c(Vec2::both(0.5));


      t2f_c4f_v2f verts[] = {
        t2f_c4f_v2f(wc, c, rect.top_left()),
        t2f_c4f_v2f(wc, c, rect.top_left()),
        t2f_c4f_v2f(wc, c, rect.bottom_left()),
        t2f_c4f_v2f(wc, c, rect.top_right()),
        t2f_c4f_v2f(wc, c, rect.bottom_right()),
        t2f_c4f_v2f(wc, c, rect.bottom_right()),
      };
      mesh.submit(sizeof(verts) / sizeof(*verts), verts);

      dirty = false;
    }


    Quad::Quad(Actor* parent, const Rect& rect)
     : Actor(parent, rect), impl(new Impl(this))
    {
      connect(this, [=](const CombinedOpacityEvent& ev) {
        impl->set_dirty("parent-opac");
      });
      set_shader(ShaderRef::t4f_c4f_v2f());
    }

    Quad::~Quad()
    {
      delete impl;
    }

    void Quad::set_geometry(const Rect& r)
    {
      if (size() != Size(r)) {
        impl->set_dirty("size");
      }
      Actor::set_geometry(r);
    }

    void Quad::set_color(const Color& c)
    {
      impl->color = c;
      impl->set_dirty("color");
    }

    Color Quad::color() const
    {
      return impl->color;
    }
    
    void Quad::paint()
    {
      Actor::paint();
      impl->draw();
    }

    void Quad::set_opacity(Float f)
    {
      Actor::set_opacity(f);
      impl->set_dirty("opac");
    }

  }
}
