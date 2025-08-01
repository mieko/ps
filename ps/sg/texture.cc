#include "texture.hh"

#include <ps/backend/vertex-format.hh>
#include <ps/backend/mesh-ref.hh>
#include <ps/backend/texture-loader/texture-loader.hh>
#include <ps/backend/texture/texture-ref.hh>

#include <ps/canvas/canvas.hh>
#include <ps/canvas/pen.hh>
#include <ps/core/application.hh>

#include "screen.hh"
#include "shader-ref.hh"

namespace Ps {
  namespace Sg {

    struct Texture::Impl: EventSink
    {
      Impl(Texture* texture);
      Impl(Texture* texture, const Size& size);

      void upload_texture(const unsigned char*);
      void upload_texture(Canvas* surface);

      void set_dirty(const char* why);
      void render();
      void paint();

      void on_texture_load(const Ps::TextureLoader::TextureLoadEvent& ev);

    public:
      Texture*           inst = nullptr;
      Color              color = Color::white();
      Size               surface_size = Size::zero();
      TextureRef         tex_ref;

      MeshRef            mesh;

      bool               dirty = true;
      bool               scale_surface_to_actor = true;

      bool               sync_actor_size = true; /* only used for loaded textures */

    private:
      Impl(const Impl& rhs);
      Impl& operator=(const Impl&);
    };

    Texture::Impl::Impl(Texture* inst, const Size& size)
     : inst(inst),
       surface_size(inst->size()),
       tex_ref(TextureRef::white())
    {
      ;
    }

    Texture::Impl::Impl(Texture* inst)
    : inst(inst),
      surface_size(inst->size()),
      tex_ref(TextureRef::white())
    {
      ;
    }

    void Texture::Impl::set_dirty(const char* why)
    {
      dirty = true;
    }

    void Texture::Impl::render()
    {
      Size sz = inst->size();
      if (! scale_surface_to_actor) {
        sz = Size(surface_size);
      }

      Color c = color.alpha_multiply(inst->combined_opacity());
      Rect coord = tex_ref.tex_coords();
      t2f_c4f_v2f verts[] = {
        t2f_c4f_v2f(coord.top_left(),     c, Point(0.0f,    0.0f)),
        t2f_c4f_v2f(coord.top_left(),     c, Point(0.0f,    0.0f)),
        t2f_c4f_v2f(coord.bottom_left(),  c, Point(0.0f,    sz.h())),
        t2f_c4f_v2f(coord.top_right(),    c, Point(sz.w(),  0.0f)),
        t2f_c4f_v2f(coord.bottom_right(), c, Point(sz.w(),  sz.h())),
        t2f_c4f_v2f(coord.bottom_right(), c, Point(sz.w(),  sz.h())),
      };

      mesh.submit(sizeof(verts) / sizeof(*verts), &verts[0]);
      dirty = false;
    }

    void Texture::Impl::paint()
    {
      if (dirty) {
        render();
      }
      mesh.draw();
    }

    void Texture::Impl::upload_texture(Canvas* surface)
    {
      tex_ref = TextureRef(surface->size());
      tex_ref.upload(surface);
    }

    void Texture::Impl::on_texture_load(const Ps::TextureLoader::TextureLoadEvent& ev)
    {
      if (ev.user_data != inst) {
        return;
      }

      ev.sender()->disconnect(this);

      inst->set_surface_size(ev.texture_info.surface->size());
      upload_texture(ev.texture_info.surface);

      if (sync_actor_size) {
        inst->set_size(ev.texture_info.surface->size());
      }
    }


/******************************************************************************/

    Texture::Texture(Actor* parent, const Rect& rect)
      : Actor(parent, rect), impl(new Impl(this, size()))
    {
      set_shader(ShaderRef::t4f_c4f_v2f());
    }

    Texture::Texture(Actor* parent, const std::string& file)
     : Actor(parent), impl(new Impl(this))
    {
      set_shader(ShaderRef::t4f_c4f_v2f());
      load_from_file(file);
    }

    Texture::~Texture()
    {
      delete impl;
    }

    void Texture::load_from_file(const std::string& file,
                                 bool sync_surface_size,
                                 bool sync_actor_size)
    {
      impl->sync_actor_size = sync_actor_size;
      app->texture_loader()->connect(impl, &Impl::on_texture_load);
      app->texture_loader()->load(file, this,
                                  sync_surface_size ? size() : Size::zero());
    }
    
    void Texture::set_surface_size(const Size& size)
    {
      if (size != impl->surface_size) {
        impl->surface_size = size;
        impl->set_dirty("set_surface_size");
      }
    }

    Size Texture::surface_size() const
    {
      return impl->surface_size;
    }

    void Texture::paint()
    {
      impl->paint();
    }

    /* the VBO encodes vertex coordinates based on w/h, so we have to
     * update it only when the size of the actor changes. */
    void Texture::set_geometry(const Ps::Rect& rect)
    {
      Actor::set_geometry(rect);
      if (size() != Size(rect)) {
        impl->set_dirty("size");
      }
    }

    void Texture::upload_texture(Canvas* surface)
    {
      set_surface_size(surface->size());
      impl->upload_texture(surface);
    }

    
    void Texture::load_from_surface(Canvas* surface,
                                    bool sync_surface_size,
                                    bool sync_actor_size)
    {
      assert(surface->format() == Canvas::FORMAT_ARGB8888);
      
      if (sync_surface_size) {
        impl->surface_size = surface->size();
        impl->set_dirty("loaded-tex");
      }

      if (sync_actor_size && surface->size() != this->size()) {
        set_size(surface->size());
        impl->set_dirty("load_from_surface diff size");
      }

      if (impl->surface_size == surface->size()) {
        upload_texture(surface);
      } else {
        D.log("! FIXME: scale!");
      }
    }


    Pen* Texture::create_pen()
    {
      Canvas* surface = new Canvas(impl->surface_size.ceil(),
                                   Canvas::FORMAT_ARGB8888);
      Pen* pen = new Pen(surface);
      return pen;
    }

    void Texture::done(Pen* pen,
                       bool sync_surface_size,
                       bool sync_actor_size)
    {
      pen->flush();
      Canvas* surface = pen->canvas();
      load_from_surface(surface, sync_surface_size, sync_actor_size);
      delete surface;
      delete pen;
    }

    void Texture::set_color(const Color& c)
    {
      if (impl->color != c) {
        impl->color = c;
        impl->set_dirty("set-color");
      }
    }

    Color Texture::color() const
    {
      return impl->color;
    }

    void Texture::set_opacity(Float opacity)
    {
      Actor::set_opacity(opacity);
      impl->set_dirty("set-opac");
    }

    void Texture::borrow_texture(const Texture* src)
    {

      impl->tex_ref = src->impl->tex_ref;
      set_surface_size(src->surface_size());
    }
    
    unsigned Texture::handle() const
    {
      return impl->tex_ref.handle();
    }


    void Texture::set_scale_surface_to_actor(bool b)
    {
      if (impl->scale_surface_to_actor != b) {
        impl->scale_surface_to_actor = b;
        impl->set_dirty("scale-surface-to-actor");
      }
    }

    bool Texture::scale_surface_to_actor() const
    {
      return impl->scale_surface_to_actor;
    }

    void Texture::bind_shader(const Matrix4& mvp) const
    {
      Actor::bind_shader(mvp);
      shader().bind_texture(impl->tex_ref);
    }

    const TextureRef& Texture::texture_ref() const
    {
      return impl->tex_ref;
    }

  }
}
