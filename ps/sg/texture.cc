#include "texture.hh"

#include <ps/backend/gl.hh>
#include <ps/backend/mesh.hh>
#include <ps/backend/texture-loader/texture-loader.hh>
#include <ps/canvas/canvas.hh>
#include <ps/canvas/pen.hh>
#include <ps/core/application.hh>

#include "screen.hh"
#include "shader.hh"
#include "batch.hh"

namespace Ps {
  namespace Sg {

    
    struct RefCountedTexture
    {
      RefCountedTexture();

      GLuint handle() const;

      void   add_ref();
      void   drop_ref();

    private:
      GLuint texture_name = 0;
      size_t refct        = 1;

    private:
      RefCountedTexture(const RefCountedTexture&);
      RefCountedTexture& operator=(const RefCountedTexture&);
      ~RefCountedTexture();
    };

    RefCountedTexture::RefCountedTexture()
    {
      glGenTextures(1, &texture_name);
    }

    RefCountedTexture::~RefCountedTexture()
    {
      glDeleteTextures(1, &texture_name);
    }

    GLuint RefCountedTexture::handle() const
    {
      return texture_name;
    }

    void RefCountedTexture::add_ref()
    {
      assert(refct > 0);
      ++refct;
    }

    void RefCountedTexture::drop_ref()
    {
      assert(refct != 0);

      if (--refct == 0) {
        delete this;
      }
    }


    
    struct Texture::Impl: EventSink
    {
      Impl(Texture* texture);

      void upload_texture(const unsigned char*);
      void upload_texture(Canvas* surface);

      void set_dirty(const char* why);
      void render();
      void paint();

      void on_texture_load(const Ps::Backend::TextureLoader::TextureLoadEvent& ev);

    public:
      Texture*           inst = nullptr;
      Color              color = Color::white();
      Size               surface_size = Size::zero();
      RefCountedTexture* ref_tex = nullptr;

      Gl::Mesh           mesh;

      bool               dirty = true;
      bool               scale_surface_to_actor = true;

      bool               sync_actor_size = true; /* only used for loaded textures */

    private:
      Impl(const Impl& rhs);
      Impl& operator=(const Impl&);
    };

    Texture::Impl::Impl(Texture* inst)
     : inst(inst),
       surface_size(inst->size()),
       ref_tex(0)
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
        sz.w = surface_size.w;
        sz.h = surface_size.h;
      }

      Color c = color.alpha_multiply(inst->combined_opacity());
      Gl::t2f_c4f_v2f verts[] = {
        Gl::t2f_c4f_v2f(Vec2(0.0, 0.0), c, Point(0.0,  0.0)),
        Gl::t2f_c4f_v2f(Vec2(0.0, 0.0), c, Point(0.0,  0.0)),
        Gl::t2f_c4f_v2f(Vec2(0.0, 1.0), c, Point(0.0,  sz.h)),
        Gl::t2f_c4f_v2f(Vec2(1.0, 0.0), c, Point(sz.w, 0.0)),
        Gl::t2f_c4f_v2f(Vec2(1.0, 1.0), c, Point(sz.w, sz.h)),
        Gl::t2f_c4f_v2f(Vec2(1.0, 1.0), c, Point(sz.w, sz.h)),
      };
      mesh.submit(sizeof(verts) / sizeof(*verts), &verts[0]);
      dirty = false;
    }

    void Texture::Impl::paint()
    {
      if (dirty) {
        render();
      }

      if (! ref_tex)
        return;
      mesh.draw();
    }

    void Texture::Impl::upload_texture(Canvas* surface)
    {
      DEBUG_CLEAR_GL_ERROR();

      if (ref_tex) {
        ref_tex->drop_ref();
      }
      
      ref_tex = new RefCountedTexture;

      glBindTexture(GL_TEXTURE_2D, ref_tex->handle());
      DEBUG_ASSERT_NO_GL_ERROR();

      glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

#if PS_GLES2
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

      size_t height = std::ceil(surface->size().height());
      size_t width = std::ceil(surface->size().width());

      Canvas::Pixel* buf = new Canvas::Pixel[width * height];
      for (size_t y = 0; y != height; ++y) {
        for (size_t x = 0; x != width; ++x) {
          Canvas::Pixel p = surface->pixels()[y * surface->pixel_stride() + x];
          /* bgra -> rgba */
          Canvas::Pixel a = (p & 0xff000000),
          r = (p & 0x00ff0000) >> 16,
          g = (p & 0x0000ff00),
          b = (p & 0x000000ff) << 16;

          p =  a | r | g | b;
          buf[y*width + x] = p;
        }
      }

      glTexImage2D(GL_TEXTURE_2D, 0,
                   GL_RGBA,
                   surface->size().w, surface->size().h,
                   0,
                   GL_RGBA, GL_UNSIGNED_BYTE, buf);
      delete[] buf;
      DEBUG_ASSERT_NO_GL_ERROR();

#else
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                      GL_LINEAR_MIPMAP_LINEAR);

      glPixelStorei(GL_UNPACK_ROW_LENGTH, surface->pixel_stride());
      glTexImage2D(GL_TEXTURE_2D, 0,
                   GL_RGBA,
                   surface->size().w, surface->size().h,
                   0,
                   GL_BGRA, GL_UNSIGNED_BYTE, surface->data());
      glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
      DEBUG_ASSERT_NO_GL_ERROR();
#endif
    }

    void Texture::Impl::on_texture_load(const Ps::Backend::TextureLoader::TextureLoadEvent& ev)
    {
      if (ev.user_data != inst)
        return;

      ev.sender()->disconnect(this);

      inst->set_surface_size(ev.texture_info.surface->size());
      upload_texture(ev.texture_info.surface);

      if (sync_actor_size) {
        inst->set_size(ev.texture_info.surface->size());
      }
    }


/******************************************************************************/

    Texture::Texture(Actor* parent, const Rect& rect)
      : Actor(parent, rect), impl(new Impl(this))
    {
      set_shader(Shader::t4f_c4f_v2f());
    }

    Texture::Texture(Actor* parent, const std::string& file)
     : Actor(parent), impl(new Impl(this))
    {
      set_shader(Shader::t4f_c4f_v2f());
      load_from_file(file);
    }

    Texture::~Texture()
    {
      if (impl->ref_tex) {
        impl->ref_tex->drop_ref();
      }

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
      Canvas* surface = new Canvas(impl->surface_size, Canvas::FORMAT_ARGB8888);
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
      assert(src);

      if (impl->ref_tex)
        impl->ref_tex->drop_ref();

      impl->ref_tex = src->impl->ref_tex;
      if (impl->ref_tex)
        impl->ref_tex->add_ref();
      set_surface_size(src->surface_size());
    }

    unsigned Texture::handle() const
    {
      return impl->ref_tex ? impl->ref_tex->handle() : 0;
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
      shader().bind_texture(*this);
    }

    #if PS_ENABLE_BATCH
    BatchKey Texture::batch_key() const
    {
      return BatchKey(Gl::t2f_c4f_v2f::format_code,
                      shader().handle(),
                      impl->ref_tex->handle());
    }

    bool Texture::can_batch() const
    {
      return true;
    }

    void Texture::batch_append(Ps::Sg::Batch& batch, Matrix4Stack& ms)
    {
      GLfloat w = size().width(),
      h = size().height();
      if (! impl->scale_surface_to_actor) {
        w = impl->surface_size.w;
        h = impl->surface_size.h;
      }
      
      Matrix4& m = ms.top();
      Color c = impl->color.alpha_multiply(combined_opacity());
      Gl::t2f_c4f_v2f verts[] = {
        Gl::t2f_c4f_v2f(Vec2(0.0, 0.0), c, m*Point::zero()),
        Gl::t2f_c4f_v2f(Vec2(0.0, 1.0), c, m*Point(0.0, h)),
        Gl::t2f_c4f_v2f(Vec2(1.0, 0.0), c, m*Point(w, 0.0)),
        Gl::t2f_c4f_v2f(Vec2(1.0, 1.0), c, m*Point(w, h)),
      };
      
      std::vector<Gl::t2f_c4f_v2f>& dst = batch.array<Gl::t2f_c4f_v2f>();
      dst.reserve(dst.size() + 6);
      dst.push_back(verts[0]);
      dst.insert(end(dst), verts, verts + 4);
      dst.push_back(dst.back());
    }
    #endif


  }
}
