#ifndef PS_BACKEND_TEXTURE_TEXTURE_MANAGER_HH
#define PS_BACKEND_TEXTURE_TEXTURE_MANAGER_HH

namespace Ps {

  class Size;
  class Rect;
  class TextureAtlas;

  /* TextureManager allocates virtual textures from an underlying list of 
   * atlases.  This is an extremely low-level interface used by TextureRef
   */
  class TextureManager: public Ps::EventSource
  {
  public:
    ps_event(TextureManagerEvent);
    ps_event(PageAllocateEvent, TextureManagerEvent,
             TextureAtlas*, page);
    ps_event(PageDeallocateEvent, TextureManagerEvent,
             TextureAtlas*, page);

  public:
    static TextureManager* instance();

  public:
    TextureManager();
    ~TextureManager();

    /* Allocates a new rectangle.  The atlas it ends up in is placed in atlas,
     * the rect it uses within the atlas is placed in dst. */
    void alloc(const Size& size, TextureAtlas** atlas, Rect* dst);

    /* Deallocates a rectangle from atlas, freeing atlas if possible. */
    void dealloc(TextureAtlas* atlas, const Rect& rect);

    /* Total number of atlases allocated */
    size_t page_count() const;

    /* Total number of textures allocated */
    size_t texture_count() const;

  private:
    TextureManager(const TextureManager&) = delete;
    TextureManager& operator=(const TextureManager&) = delete;

  private:
    struct Impl;
    Impl*  impl;
  };

  

}

#endif