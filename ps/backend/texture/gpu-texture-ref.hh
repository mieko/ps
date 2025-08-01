#ifndef PS_BACKEND_TEXTURE_GPU_TEXTURE_REF_HH
#define PS_BACKEND_TEXTURE_GPU_TEXTURE_REF_HH

#include <ps/geom/size.hh>

namespace Ps {

  class Canvas;

  class GpuTextureRef
  {
  public:
    /* Initialize with a size */
    GpuTextureRef(const Size& size);

    /* Initialize with a canvas subrect */
    GpuTextureRef(Canvas* src, const Rect& src_rect);

    /* Initialize with a GpuTexture subrect */
    GpuTextureRef(const GpuTextureRef& src, const Rect& src_rect);

    GpuTextureRef(const GpuTextureRef&);
    GpuTextureRef& operator=(const GpuTextureRef&);

  public:
    ~GpuTextureRef();

  public:
    Size     size() const;

    /* The hardware handle (texture name) */
    unsigned handle() const;

    /* Replaces the region in `dst_rect' with the subrect */
    void     upload(const GpuTextureRef& src,
                    const Rect& src_rect,
                    const Rect& dst_rect);

    void     upload(Canvas* src,
                    const Rect& src_rect,
                    const Rect& dst_rect);

    /* Copies GPU data into the canvas at dst */
    void     download(Canvas* dst,
                      const Rect& dst_rect,
                      const Rect& src_rect) const;

  private:
    struct Impl;
    Impl*  impl = nullptr;
  };

}

#endif
