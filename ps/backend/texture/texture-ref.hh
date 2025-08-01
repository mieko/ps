#ifndef PS_BACKEND_TEXTURE_TEXTURE_REF_HH
#define PS_BACKEND_TEXTURE_TEXTURE_REF_HH

#include <ps/geom/point.hh>
#include <ps/geom/size.hh>
#include <ps/geom/rect.hh>
#include <ps/backend/texture/texture-atlas.hh>

namespace Ps {
  class GpuTextureRef;
  class TextureAtlas;
  class TextureManager;
  class Canvas;
  class Point;

  /* This is a reference-counted, value-type Texture object.  It references a
   * location in an atlas.  Think of this as your "Texture object".  When 
   * building vertices, use the 'c' (coordinate) and 'a' (image space coordinate)
   * members.
   */
  class TextureRef
  {
  public:
    TextureRef(const Size& size);
    TextureRef(Canvas* canvas, const Rect& rect);
    TextureRef(Canvas* canvas);

    TextureRef(const TextureRef&);
    TextureRef& operator=(const TextureRef&);
    ~TextureRef();

  public:
    void              upload(Canvas* canvas);

    /* Texture coordinates in Atlas 0..1 space */
    Rect              tex_coords() const;

    /* Image coordinates in bitmap space */
    Rect              image_coords() const;

    unsigned          handle() const;

    GpuTextureRef&    gpu_texture() const;
    TextureAtlas*     atlas() const;

    Size              size() const;

    /* Transforms normalized [0..1] texcoords from the texture to the atlas */
    Vec2              c(Vec2) const;

    /* Converts image space [0..width) to 0..1 coordinate space within the
     * atlas */
    Vec2              a(Point p) const;

    /* A white, 'false' texture for rendering geometries without a texture 
     * reference */
    static TextureRef white();

  private:

    /* These are values cached so they can be inlined. */
    Vec2     texoff   = Vec2::zero();
    Vec2     texscale = Vec2::one();
    Vec2     atscale  = Vec2::one();
    unsigned gpuhan   = 0;

  private:
    struct Impl;
    Impl*  impl;
  };

  inline unsigned TextureRef::handle() const
  {
    return gpuhan;
  }

  inline Vec2 TextureRef::c(Vec2 p) const
  {
    return (texoff * atscale) + (p * texscale);
  }

  inline Vec2 TextureRef::a(Point p) const
  {
    return (texoff + p) * atscale;
  }
}

#endif