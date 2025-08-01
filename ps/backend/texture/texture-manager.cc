#include "texture-manager.hh"
#include "gpu-texture-ref.hh"
#include "texture-atlas.hh"

#include <ps/geom/max-rects.hh>
#include <ps/geom/size.hh>
#include <ps/geom/rect.hh>
#include <ps/canvas/canvas.hh>
#include <cassert>
#include <algorithm>

namespace Ps {
  
  /* TextureManager */
  struct TextureManager::Impl
  {
  public:
    Impl(TextureManager* inst);

    bool alloc_from_page(const Size&, TextureAtlas* page, Rect* dst);
    bool alloc_from_new_page(const Size&, TextureAtlas** page, Rect* dst);

  public:
    TextureManager*              inst;
    std::vector<TextureAtlas*>   pages;
    Size                         page_size = Size(PS_ATLAS_SIZE,
                                                  PS_ATLAS_SIZE);

  };

  TextureManager::Impl::Impl(TextureManager* inst)
    : inst(inst)
  {
    ;
  }

  bool TextureManager::Impl::alloc_from_page(const Size& size,
                                             Ps::TextureAtlas* page,
                                             Rect* dst)
  {
    assert(size.integer());
    assert(page != nullptr && dst != nullptr);

    *dst = page->alloc(size);

    if (! dst->empty()) {
      D.log("alloc_from_page: ", *page, *dst);
    }

    return !dst->empty();
  }

  bool TextureManager::Impl::alloc_from_new_page(const Ps::Size& size,
                                                 TextureAtlas** page,
                                                 Rect* dst)
  {
    assert(size.integer());
    assert(page != nullptr && dst != nullptr);

    /* If the standard page size won't hold it, it gets its own texture */
    bool single_tex = !page_size.can_fit(size);
    if (single_tex) {
      /* no border on single item... */
      *page = new TextureAtlas(size, 0);
      D.log("Allocated new [singu] TextureAtlas: ", *page);
    } else {
      /* pick up default border */
      *page = new TextureAtlas(page_size);
      D.log("Allocated new [multi] TextureAtlas: ", *page);
    }

    pages.push_back(*page);

    bool b = alloc_from_page(size, *page, dst);
    assert(b);

    inst->emit(PageAllocateEvent(*page));
    return b;
  }

  TextureManager::TextureManager()
    : impl(new Impl(this))
  {
    ;
  }

  TextureManager::~TextureManager()
  {
    for (auto& p: impl->pages) {
      emit(PageDeallocateEvent(p));
      delete p;
    }
    
    delete impl;
  }

  void TextureManager::alloc(const Size& size, TextureAtlas** atlas, Rect* dst)
  {
    for (auto& p: impl->pages) {
      if (impl->alloc_from_page(size, p, dst)) {
        *atlas = p;
        return;
      }
    }

    impl->alloc_from_new_page(size, atlas, dst);
  }

  void TextureManager::dealloc(Ps::TextureAtlas* atlas, const Ps::Rect& rect)
  {
    assert(atlas != nullptr);
    
    atlas->dealloc(rect);
    if (atlas->empty()) {
      auto it = std::find(begin(impl->pages), end(impl->pages), atlas);
      assert(it != end(impl->pages));
      emit(PageDeallocateEvent(atlas));
      delete atlas;
      impl->pages.erase(it);
    }
  }

  size_t TextureManager::page_count() const
  {
    return impl->pages.size();
  }

  size_t TextureManager::texture_count() const
  {
    size_t result = 0;
    for (auto& it: impl->pages) {
      result += it->rectangles().size();
    }
    return result;
  }

  TextureManager* TextureManager::instance()
  {
    static TextureManager r;
    return &r;
  }


}