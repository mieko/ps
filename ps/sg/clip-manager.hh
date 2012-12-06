#ifndef PS_SG_CLIP_MANAGER_HH
#define PS_SG_CLIP_MANAGER_HH

namespace Ps {

  namespace Gl {
    class Mesh;
  }

  class Rect;
  class Matrix4;

  /* ClipManager keeps a stack of clip regions.  It uses the stencil buffer,
   * therefore it actually projects rect to the screen.
   */
  class ClipManager
  {
  public:
    /* Push arbitrary geometry. */
    static void      push(const Gl::Mesh& mesh, const Matrix4& projected);

    /* Push a rectangle */
    static void      push(const Rect& rect, const Matrix4& projected);

    /* Substract top item from the clip region. */
    static void      pop();

    /* How "deep" the current clip is.  0 implies clipping isn't being used. */
    static size_t    depth();

    /* By default, we use the lower 8 bits of the stencil buffer (0xff), which 
     * allows (2**8)-1 (AKA 255) nested clips.  This can be restricted further 
     * here. 
     */
    static unsigned  stencil_mask();
    static void      set_stencil_mask(unsigned);

  private:
    struct Impl;
    static Impl* impl;
  };


}

#endif

