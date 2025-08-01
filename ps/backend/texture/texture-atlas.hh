#ifndef PS_BACKEND_TEXTURE_TEXTURE_ATLAS_HH
#define PS_BACKEND_TEXTURE_TEXTURE_ATLAS_HH

#include <iosfwd>

namespace Ps {

  class Size;
  class Rect;
  class GpuTextureRef;

  /* Allocates a GpuTextureRef and manages allocated rectangles within it.
   * Rectangles are allocated with an optional border, the the resulting
   * texcoords can be retrieved given an image rect.
   */
  class TextureAtlas
  {
  public:
    /* Creates an atlas with an underlying GPU texture size of `size', with 
     * `border' pixels between images.
     */
    TextureAtlas(const Size& size,
                 size_t border = PS_ATLAS_BORDER);
    ~TextureAtlas();

    /* Tries to allocate a rect for `size'.  On failure, returns Rect::zero() */
    Rect              alloc(const Size&);

    /* deallocates a rectangle from the atlas*/
    void              dealloc(const Rect& rect);

    /* Returns the underlying GpuTexture */
    GpuTextureRef&    gpu_texture() const;

    /* Returns the 0..1 normalized texture coordinates for `rect' */
    Rect              tex_coord_rect(const Rect&);

    /* Size of the underlying GpuTexture */
    Size              size() const;

    /* True iff this atlas has no allocated rectangles */
    bool              empty() const;

    const std::vector<Rect>&
                      rectangles() const;

    Float             occupancy() const;

  public:
    TextureAtlas(const TextureAtlas&) = delete;
    TextureAtlas& operator=(const TextureAtlas&) = delete;

  private:
    struct Impl;
    Impl*  impl;
  };


  std::ostream& operator<<(std::ostream& os, const Ps::TextureAtlas& r);
}

#endif
