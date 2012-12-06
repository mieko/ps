#ifndef PS_GEOM_ATLAS_HH
#define PS_GEOM_ATLAS_HH

#include "rect.hh"
#include "size.hh"

#include <vector>

namespace Ps {
  class Rect;
  class Size;

  class Atlas
  {
  public:
    Atlas(const Size& size, unsigned border_width = 1);
    ~Atlas();

    bool      re_sort();
    unsigned  free_area() const;
    bool      pack(void* id, const Size& size, Rect* dst);
    bool      get(void* id, Rect* dst);
    Rect      remove(void* id);
    void      resize(const Size& size);

  private:
    struct Impl;
    Impl* impl;
  };

}

#endif
