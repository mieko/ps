#include "texture-atlas.hh"
#include "gpu-texture-ref.hh"

#include <ps/geom/max-rects.hh>
#include <ps/geom/rect.hh>
#include <ps/geom/size.hh>

#include <cassert>

namespace Ps {

  struct TextureAtlas::Impl
  {
    Impl(TextureAtlas* inst, const Size& size);

    Rect borderize(const Rect&);
    Rect deborderize(const Rect&);

    Size borderize(const Size& sz);
    Size deborderize(const Size& sz);

  public:
    TextureAtlas*   inst       = nullptr;
    MaxRects        max_rects;
    GpuTextureRef   texture;
    size_t          border     = 0;
  };

  TextureAtlas::Impl::Impl(TextureAtlas* inst, const Size& size)
    : inst(inst), max_rects(size), texture(size)
  {
    ;
  }


  Size TextureAtlas::Impl::borderize(const Size& sz)
  {
    Vec2 v = sz.to_vec2() + Vec2::both(2 * border);
    return Size(v.x(), v.y());
  }

  Size TextureAtlas::Impl::deborderize(const Size& sz)
  {
    Vec2 v = sz.to_vec2() - Vec2::both(2 * border);
    return Size(v.x(), v.y());
  }

  Rect TextureAtlas::Impl::borderize(const Rect& r)
  {
    assert(r.integer() && !r.empty());
    return Rect(r.top_left() - border, r.bottom_right() + border);
  }

  Rect TextureAtlas::Impl::deborderize(const Ps::Rect& r)
  {
    assert(r.integer() && !r.empty());
    return Rect(r.top_left() + border, r.bottom_right() - border);
  }

  TextureAtlas::TextureAtlas(const Size& size, size_t border)
    : impl(new Impl(this, size))
  {
    assert(size.integer() && ! size.empty());
    impl->border = border;
  }

  TextureAtlas::~TextureAtlas()
  {
    delete impl;
  }

  Rect TextureAtlas::alloc(const Size& size)
  {
    assert(size.integer() && !size.empty());

    Rect result = impl->max_rects.insert(impl->borderize(size));

    if (! result.empty()) {
      result = impl->deborderize(result);
    }

    return result;
  }

  void TextureAtlas::dealloc(const Ps::Rect& rect)
  {
    assert(! rect.empty() && rect.integer());

    impl->max_rects.remove(impl->borderize(rect));
  }

  GpuTextureRef& TextureAtlas::gpu_texture() const
  {
    return impl->texture;
  }

  Rect TextureAtlas::tex_coord_rect(const Rect& rect)
  {
    assert(! rect.empty());
    assert(! this->empty());
    assert(rect.integer());

    Vec2 scale_factor = Vec2::both(1.0) / (impl->texture.size().to_vec2());
    return Rect(rect.top_left() * scale_factor,
                rect.bottom_right() * scale_factor);
  }

  Size TextureAtlas::size() const
  {
    return impl->max_rects.size();
  }

  bool TextureAtlas::empty() const
  {
    return impl->max_rects.rectangles().empty();
  }

  const std::vector<Rect>& TextureAtlas::rectangles() const
  {
    return impl->max_rects.rectangles();
  }

  Float TextureAtlas::occupancy() const
  {
    return impl->max_rects.occupancy();
  }


  std::ostream& operator<<(std::ostream& os, const Ps::TextureAtlas& r)
  {
    os << "TextureAtlas(size: " << r.size() <<
                  ", entries: " << r.rectangles().size() <<
                  ", occupancy: " << r.occupancy() << ")";
    return os;
  }
}