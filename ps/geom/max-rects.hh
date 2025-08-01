#ifndef PS_GEOM_MAX_RECTS_HH
#define PS_GEOM_MAX_RECTS_HH

/* 
 * MaxRects is a 2D bin-packing algorithm that is pretty awesome all-around.
 * You insert a Size, and it returns a Rect which is available.
 *
 * Based on Jukka Jylänki's public domain code at:
 *   https://github.com/juj/RectangleBinPack/
 *
 * The paper is worth reading.
 *
 * This corresponds to MAXRECTS-BSSF-BNF.  We've stripped all the other 
 * heuristics, converted it to use the Ps::Geom types, and generally
 * simplified to our case.  This version can remove rectangles, and the bin
 * can be resized (grown).
 *
 * MaxRects can generate more efficient packings if given multiple Sizes at
 * once, but its piece-by-piece operation is decent, too.
 *
 * When MaxRects cannot allocate space, it will return Rect::zero()
 *
 */

#include "point.hh"
#include "rect.hh"
#include "size.hh"

#include <vector>

namespace Ps {
  
  class MaxRects
  {
  public:
    explicit MaxRects(const Size& bin_size);

    /* Inserts a single rectangle into the bin, possibly rotated.  Returns
     *  Rect::zero() on fail. 
     */
    Rect                      insert(const Size& size);

    /* Inserts the given list of rectangles in an offline/batch mode, possibly
     * rotated.   The result vector is parallel to the input vector.  MaxRects
     * will place what it can, and return Rect::zero() for entries that do not
     * fit.
     */
    std::vector<Rect>         insert(const std::vector<Size>& rects);

    /* de-allocates a rectangle */
    void                      remove(const Rect& rect);

    /* de-allocates a list of rectangles */
    void                      remove(const std::vector<Rect>& rects);

    /* Computes the ratio of used surface area to the total bin area. */
    Float                     occupancy() const;

    /* Returns a list of the currently allocated rectangles. */
    const std::vector<Rect>&  rectangles() const;

    /* if allow_rotate is enabled, insert may rotate your geometry in order to
     * find a spot.  You can detect this by comparing the submitted width 
     * against the returned width.  Defaults to false
     */
    void                      set_allow_rotate(bool b);
    bool                      allow_rotate() const;

    /* The size of the bin.  It grows to the right and downward, so existing
     * allocated rectangles are preserved.  The size of the bin can grow, but
     * cannot shrink.
     */
    void                      set_size(const Size&);
    Size                      size() const;

  private:
    Rect find_pos(const Size& size, Vec2* score = nullptr) const;
    void place(const Rect& node, bool prune = true);
    bool split_free_node(const Rect& free_node, const Rect& used_node);
    void reclaim(const Rect& r);
    void prune();
    void re_place_used();

  private:
    Size              bin_size;
    std::vector<Rect> used_rects;
    std::vector<Rect> free_rects;
    bool              allow_rotate_ = false;

    void*             move_data     = nullptr;
  };
}

#endif 