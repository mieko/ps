#include "texture-ref.hh"
#include "texture-manager.hh"
#include "texture-atlas.hh"
#include "gpu-texture-ref.hh"

#include <ps/geom/rect.hh>
#include <ps/geom/size.hh>

#include <ps/canvas/canvas.hh>

namespace Ps {

  struct RefcountedTextureRef
  {

    void ref_up();
    void ref_down();

    size_t          refct         = 1;
    TextureAtlas*   page          = nullptr;
    Rect            image_coords;
    Rect            tex_coords;
  };

  void RefcountedTextureRef::ref_up()
  {
    ++refct;
  }

  void RefcountedTextureRef::ref_down()
  {
    if (--refct == 0) {
      TextureManager::instance()->dealloc(page, image_coords);
      delete this;
    }
  }

  struct TextureRef::Impl
  {
    Impl(TextureRef* inst);

    void update_cache();
    void initialize_with_size(const Size&);

    TextureRef*           inst = nullptr;
    RefcountedTextureRef* ref  = nullptr;
  };

  TextureRef::Impl::Impl(TextureRef* inst)
    : inst(inst)
  {
    ;
  }

  void TextureRef::Impl::initialize_with_size(const Ps::Size& sz)
  {
    ref = new RefcountedTextureRef;
    TextureManager::instance()->alloc(sz,
                                      &ref->page,
                                      &ref->image_coords);
    ref->tex_coords = ref->page->tex_coord_rect(ref->image_coords);
    update_cache();
  }


  void TextureRef::Impl::update_cache()
  {
    Vec2 whole = ref->page->size().to_vec2();
    Vec2 part  = Size(ref->image_coords).to_vec2();

    inst->texscale   = part / whole;
    inst->texoff     = ref->image_coords.top_left();
    inst->atscale    = Vec2::one() / whole;
    inst->gpuhan     = ref->page->gpu_texture().handle();
  }


  TextureRef::TextureRef(const Size& size)
    : impl(new Impl(this))
  {
    assert(size.integer());
    impl->initialize_with_size(size);
  }

  TextureRef::TextureRef(Canvas* canvas, const Rect& rect)
   : impl(new Impl(this))
  {
    impl->initialize_with_size(canvas->size());

    Canvas tmp = canvas->subview(rect);
    upload(&tmp);
  }

  TextureRef::TextureRef(Canvas* canvas)
   : impl(new Impl(this))
  {
    assert(canvas != nullptr);
    impl->initialize_with_size(canvas->size());
    upload(canvas);
  }

  TextureRef::TextureRef(const TextureRef& rhs)
    : impl(new Impl(this))
  {
    impl->ref = rhs.impl->ref;
    impl->ref->ref_up();
    impl->update_cache();
  }

  TextureRef::~TextureRef()
  {
    impl->ref->ref_down();
    delete impl;
  }

  TextureRef& TextureRef::operator=(const TextureRef& rhs)
  {
    rhs.impl->ref->ref_up();
    impl->ref->ref_down();
    impl->ref = rhs.impl->ref;

    impl->update_cache();
    return *this;
  }


  void TextureRef::upload(Canvas* canvas)
  {
    assert(Size(image_coords()).can_fit(canvas->size()));
    gpu_texture().upload(canvas, Rect(canvas->size()), image_coords());
    impl->update_cache();
  }

  Rect TextureRef::tex_coords() const
  {
    return impl->ref->tex_coords;
  }
  
  Rect TextureRef::image_coords() const
  {
    return impl->ref->image_coords;
  }

  GpuTextureRef& TextureRef::gpu_texture() const
  {
    return impl->ref->page->gpu_texture();
  }

  TextureAtlas* TextureRef::atlas() const
  {
    return impl->ref->page;
  }

  Size TextureRef::size() const
  {
    return Size(image_coords());
  }

  TextureRef TextureRef::white()
  {
    enum { tex_size = 2 };

    static TextureRef r(Size(tex_size, tex_size));
    static bool done = false;
    if (! done) {
      done = true;      
      Canvas::Pixel pixels[tex_size * tex_size] = {
        0xffffffff, 0xffffffff,
        0xffffffff, 0xffffffff,
      };
      Canvas canvas(pixels, Size(tex_size, tex_size), tex_size);
      r.upload(&canvas);
    }
    return r;
  }

}
