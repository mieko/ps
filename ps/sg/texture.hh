#ifndef PS_SG_TEXTURE_HH
#define PS_SG_TEXTURE_HH

#include <string>
#include <stdexcept>

#include "actor.hh"
#include "colorable.hh"
#include "../geom/color.hh"

/* A texture can be used as a normal, high-level Actor, but also has lower-level
 * facilities for sharing and uploading textures to consume memory.  You only
 * have to start worrying about things when you use set_texture_name or
 * get_texture_name.  For example:
 *
 *   Texture* a = new Texture(parent, "whatever.png")
 *   Texture* b = new Texture(parent);
 *   b->borrow_texture(a)
 *
 * 'a' owns the texture data.  'a' must stay alive as long as 'b' still
 * references it.  'b's can come and go all they like.  'b' can have it's own
 * color and transformation: only the texture data is shared.  Note that it is
 * perfectly valid, and suggested, to create un-parented textures to store
 * common data.
 *
 * Recall that textures created without a parent are still assigned a screen
 * (the default screen), so unless you're doing something weird, just creating
 * a null parent Texture is fine.
 */

#include <ps/canvas/pen.hh>

namespace Ps {

  class Canvas;

  namespace Sg {

    class Texture: public Actor,
                   public Colorable
    {
    public:
      ps_sg_actor(Texture, Actor, "Ps::Sg::Texture");

      explicit Texture(Actor* parent, const Rect& rect = Rect());
      Texture(Actor* parent, const std::string& file);
      virtual ~Texture();

      virtual void      load_from_file(const std::string& file,
                                       bool sync_surface_size = true,
                                       bool sync_actor_size = true);

      virtual void      set_surface_size(const Size& size);
      virtual Size      surface_size() const;

      virtual void      paint() override;
      virtual void      set_geometry(const Ps::Rect& rect) override;

      virtual void      set_scale_surface_to_actor(bool b);
      virtual bool      scale_surface_to_actor() const;

      
      virtual Pen*      create_pen();
      virtual void      done(Pen* pen,
                             bool sync_surface_size = true,
                             bool sync_actor_size = true);

      virtual void      upload_texture(Canvas* surface);
      void              load_from_surface(Canvas* surface,
                                          bool sync_surface_size,
                                          bool sync_actor_size);


      virtual void      set_color(const Color& c) override;
      virtual Color     color() const override;
      
      virtual void      set_opacity(Float opacity) override;

      virtual void      borrow_texture(const Texture* src);

      virtual unsigned  handle() const;

      virtual void      bind_shader(const Matrix4& mvp) const override;

      #if PS_ENABLE_BATCH
      virtual BatchKey  batch_key() const override;
      virtual bool      can_batch() const override;
      virtual void      batch_append(Batch& dst, Matrix4Stack& m) override;
      #endif

    public:

      class LoadError: public ::std::runtime_error
      {
      public:
        LoadError(const std::string& s)
         : ::std::runtime_error(s) {}
      };

    private:
      struct Impl;
      Impl*  impl;
    };

  }
}

#endif
