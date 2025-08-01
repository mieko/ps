#include "max-rects.hh"

#include <cassert>
#include <algorithm>

namespace Ps {

  MaxRects::MaxRects(const Size& bin_size)
    : bin_size(bin_size)
  {
    re_place_used();
  }

  Rect MaxRects::insert(const Size& size)
  {
    assert(! size.empty());

    Rect r = find_pos(size);

    if (! r.empty()) {
      place(r);
    }

    return r;
  }

  std::vector<Rect> MaxRects::insert(const std::vector<Size>& rects2)
  {
    std::vector<Size>   rects(rects2);
    std::vector<size_t> indices(rects.size(), 0);
    std::vector<Rect>   dst(rects.size(), Rect::zero());

    for (size_t i = 0; i != rects.size(); ++i) {
      indices[i] = i;
    }    

    while(! rects.empty()) {
      Vec2 best_score = Vec2::max_finite();
      int  best_index = -1;
      Rect best_node = Rect::zero();

      for(size_t i = 0; i != rects.size(); ++i) {
        Rect candidate = find_pos(rects[i], &best_score);
        if (! candidate.empty()) {
          best_node  = candidate;
          best_index = i;
        }
      }

      if (best_index != -1) {
        dst[indices[best_index]] = best_node;
        place(best_node);
      }
      
      rects.erase(rects.begin() + best_index);
      indices.erase(indices.begin() + best_index);
    }

    return dst;
  }

  void MaxRects::remove(const Ps::Rect& rect)
  {
    auto it = std::find(begin(used_rects), end(used_rects), rect);
    assert(it != end(used_rects));
    used_rects.erase(it);
    re_place_used();
  }

  void MaxRects::remove(const std::vector<Rect>& rects)
  {
    std::vector<Rect> input(rects);
    std::sort(begin(input), end(input));
    std::sort(begin(used_rects), end(used_rects));

    std::vector<Rect> dst(used_rects.size(), Rect::zero());
    std::set_intersection(begin(used_rects), end(used_rects),
                          begin(rects), end(rects), begin(dst));
    this->used_rects = dst;
    re_place_used();
  }

  /* Computes the ratio of used surface area. */
  float MaxRects::occupancy() const
  {
    Float used_area = 0.0f;

    for (auto& r: used_rects) {
      used_area += r.area();
    }

    return used_area / bin_size.area();
  }

  const std::vector<Rect>& MaxRects::rectangles() const
  {
    return used_rects;
  }

  void MaxRects::set_size(const Ps::Size& new_size)
  {
    assert(new_size.can_fit(bin_size));

    if (new_size != bin_size) {
      bin_size = new_size;
      re_place_used();
    }
  }

  Size MaxRects::size() const
  {
    return bin_size;
  }

  void MaxRects::place(const Rect& node, bool prune)
  {
    size_t n = free_rects.size();
    for(size_t i = 0; i != n; ++i) {
      if (split_free_node(free_rects[i], node)) {
        free_rects.erase(free_rects.begin() + i);
        --i;
        --n;
      }
    }

    if (prune) {
      this->prune();
    }

    used_rects.push_back(node);
  }


  /* Will only return a position(and update score) if it can do better than
   * score.  When it can't, score is unmodified and we return Rect::zero() 
   */
  Rect MaxRects::find_pos(const Size& size, Vec2* score) const
  {
    Vec2 best = score ? *score : Vec2::max_finite();
    Rect r = Rect::zero();

    if (size.w() > bin_size.w() || size.h() > bin_size.h()) {
      return r;
    }

    for (auto& fr: free_rects) {
      // Try to place the rectangle in upright (non-flipped) orientation.
      if (fr.w() >= size.w() && fr.h() >= size.h()) {
        Vec2 left(std::fabs(fr.w() - size.w()),
                  std::fabs(fr.h() - size.h()));

        /* (short, long) */
        Vec2 fit(std::min(left.x(), left.y()),
                 std::max(left.x(), left.y()));

        if (fit.x() < best.x() || (fit.x() == best.x() && fit.y() < best.y())) {
          r = Rect(fr.top_left(), size);
          best = fit;
        }
      }

      if (allow_rotate_ && fr.w() >= size.h() && fr.h() >= size.w()) {
        Vec2 left(std::fabs(fr.w() - size.h()),
                  std::fabs(fr.h() - size.w()));
        Vec2 fit(std::min(left.x(), left.y()),
                 std::max(left.x(), left.y()));
      
        if (fit.x() < best.x() || (fit.x() == best.x() && fit.y() < best.y())) {
          r = Rect(fr.top_left(), size);
          best = fit;
        }
      }
    }

    if (! r.empty() && score != nullptr) {
      *score = best;
    }

    return r;
  }


  bool MaxRects::split_free_node(const Rect& free_node, const Rect& used_node)
  {
    if (! used_node.intersects(free_node)) {
      return false;
    }

    if (used_node.x() < free_node.x2() && used_node.x2() > free_node.x()) {
      // New node at the top side of the used node.
      if (used_node.y() > free_node.y() && used_node.y() < free_node.y2()) {
        free_rects.push_back(Rect(free_node.top_left(),
                                  Size(free_node.w(),
                                       used_node.y() - free_node.y())));
      }

      // New node at the bottom side of the used node.
      if (used_node.y2() < free_node.y2()) {
        free_rects.push_back(Rect(Point(free_node.x(), used_node.y2()),
                                  Size(free_node.w(),
                                       free_node.y2() - used_node.y2())));
      }
    }

    if (used_node.y() < free_node.y2() && used_node.y2() > free_node.y()) {
      // New node at the left side of the used node.
      if (used_node.x() > free_node.x() && used_node.x() < free_node.x2()) {
        free_rects.push_back(Rect(free_node.top_left(),
                                  Size(used_node.x() - free_node.x(),
                                       free_node.h())));
      }

      // New node at the right side of the used node.
      if (used_node.x2() < free_node.x2()) {
        free_rects.push_back(Rect(Point(used_node.x2(), free_node.y()),
                                  Size(free_node.x2() - used_node.x2(),
                                       free_node.h())));
      }
    }

    return true;
  }

  void MaxRects::prune()
  {
    /* Go through each pair and remove any rectangle that is redundant. */
    for(size_t i = 0; i != free_rects.size(); ++i) {
      for(size_t j = i + 1; j != free_rects.size(); ++j) {

        if (free_rects[i].includes(free_rects[j])) {
          free_rects.erase(free_rects.begin() + i);
          --i;
          break;
        }

        if (free_rects[j].includes(free_rects[i])) {
          free_rects.erase(free_rects.begin() + j);
          --j;
        }
        
      }
    }
  }

  /* Clears all book-keeping, and then re-inserts all allocated rects where they
   * were.  This makes sure the free_rects stay accurate, so they don't get
   * wasted after a removal or resize.  We wait and prune in the end.
   */
  void MaxRects::re_place_used()
  {
    free_rects.clear();
    free_rects.push_back(this->bin_size);

    std::vector<Rect> existing(used_rects);
    used_rects.clear();

    for (auto& v: existing) {
      place(v, false);
    }
    prune();

    #ifndef NDEBUG
    assert(existing.size() == used_rects.size());
    for (auto& v: existing) {
      auto it = std::find(begin(used_rects), end(used_rects), v);
      assert(it != end(used_rects));
    }
    #endif
  }


}