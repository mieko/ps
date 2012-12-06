#include "quad.hh"

#include <ps/backend/gl.hh>
#include <ps/backend/mesh.hh>
#include <ps/canvas/pen.hh>
#include <ps/sg/screen.hh>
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
      Gl::Mesh  mesh;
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

      Gl::c4f_v2f verts[] = {
        Gl::c4f_v2f(c, rect.bottom_left()),
        Gl::c4f_v2f(c, rect.bottom_right()),
        Gl::c4f_v2f(c, rect.top_left()),
        Gl::c4f_v2f(c, rect.top_right()),
      };
      mesh.submit(4, verts);

      dirty = false;
    }


    Quad::Quad(Actor* parent, const Rect& rect)
     : Actor(parent, rect), impl(new Impl(this))
    {
      connect(this, [=](const CombinedOpacityEvent& ev) {
        impl->set_dirty("parent-opac");
      });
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
