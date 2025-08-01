#include "grid-layout.hh"

#include <vector>
#include <algorithm>

namespace Ps {
  namespace Sg {

    namespace {
      
      bool compare_layout_cells(const GridLayoutCell& l,
                                const GridLayoutCell& r)
      {
        if (l.y < r.y) {
          return true;
        } else if (l.y == r.y) {
          return l.x < r.x;
        }
        return false;
      }


      typedef std::vector<GridLayoutCell> CellList;
      typedef std::vector<Float>          DimensionList;

      struct GridLayoutMap
      {
        GridLayoutMap(const CellList& cells, const Size& size);

        void layout(const CellList& cells, const Size& size);

        void reset();
        void calculate_dims(const CellList& cells);
        void assign_fixed_sizes(const CellList& cells);
        void assign_unspecified(const CellList& cells, const Size& size);
        void calculate_offsets(const CellList& cells);
        void place_cells(const CellList& cells);
        void place_in_rect(const Rect& r, GridLayoutCell cell);

      public:
        static const Float UNSPECIFIED;

        DimensionList col_widths;
        DimensionList row_heights;

        DimensionList col_offsets;
        DimensionList row_offsets;
      };

      const Float GridLayoutMap::UNSPECIFIED = -1.0f;

      GridLayoutMap::GridLayoutMap(const CellList& cells, const Size& size)
      {
        layout(cells, size);
      }

      void GridLayoutMap::reset()
      {
        col_widths.clear();
        row_heights.clear();
        col_offsets.clear();
        row_offsets.clear();
      }

      void GridLayoutMap::layout(const CellList &cells, const Size& size)
      {
        reset();
        calculate_dims(cells);
        assign_fixed_sizes(cells);
        assign_unspecified(cells, size);
        calculate_offsets(cells);
        place_cells(cells);
      }

      /* Find out how big our grid is.  Assign every size to -1, that is, with
       * this list of cells, we'll need an MxN grid to accomidate
       */
      void GridLayoutMap::calculate_dims(const CellList& cells)
      {
        size_t max_x = 0, max_y = 0;
        for (auto& c: cells) {
          size_t this_x = c.x + (c.hspan);
          size_t this_y = c.y + (c.vspan);
          max_x = std::max(this_x, max_x);
          max_y = std::max(this_y, max_y);
        }
        col_widths  = DimensionList(max_x, UNSPECIFIED);
        row_heights = DimensionList(max_y, UNSPECIFIED);
      }

      /* We run through the cell list an apply actual dimentions to col_widths
       * and row_heights where they can be caculated.
       */
      void GridLayoutMap::assign_fixed_sizes(const CellList& cells)
      {
        for (auto& c: cells) {
          if (c.attach) {
            col_widths[c.x] = std::max(col_widths[c.x],
                                       c.attach->size().width() / c.hspan);
            row_heights[c.y] = std::max(row_heights[c.y],
                                        c.attach->size().height() / c.vspan);
          }
        }
      }

      /* Our grid still has UNSPECIFIED values.  Calculate what they should be,
       * given a concrete size, and replace them.
       */
      void GridLayoutMap::assign_unspecified(const CellList& cells,
                                             const Ps::Size& size)
      {
        Float  x_remaining = size.w();
        size_t x_unspec_ct = 0;
        for (auto& col: col_widths) {
          if (col == UNSPECIFIED) {
            ++x_unspec_ct;
          } else {
            x_remaining -= col;
          }
        }

        Float  y_remaining = size.h();
        size_t y_unspec_ct = 0;
        for (auto& row: row_heights) {
          if (row == UNSPECIFIED) {
            ++y_unspec_ct;
          } else {
            y_remaining -= row;
          }
        }

        std::replace(begin(col_widths), end(col_widths),
                     UNSPECIFIED, x_remaining / x_unspec_ct);
        
        std::replace(begin(row_heights), end(row_heights),
                     UNSPECIFIED, y_remaining / y_unspec_ct);
      }

      void GridLayoutMap::calculate_offsets(const CellList& cells)
      {
        col_offsets.push_back(0.0f);
        for (auto& col: col_widths) {
          col_offsets.push_back(col_offsets.back() + col);
        }

        row_offsets.push_back(0.0f);
        for (auto& row: row_heights) {
          row_offsets.push_back(row_offsets.back() + row);
        }

      }

      void GridLayoutMap::place_cells(const CellList& cells)
      {
        for (auto& c: cells) {
          assert(c.x+1 < col_offsets.size() && c.y+1 < row_offsets.size());
          Rect r(Point(col_offsets[c.x], row_offsets[c.y]),
                 Point(col_offsets[c.x+1], row_offsets[c.y+1]));
          place_in_rect(r, c);
        }
      }

      void GridLayoutMap::place_in_rect(const Ps::Rect& r,
                                        Ps::Sg::GridLayoutCell cell)
      {
        cell.attach->set_geometry(r);
      }
      
    }



    
    struct GridLayout::Impl: public Ps::EventSink
    {
      Impl(GridLayout* inst);

      CellList::iterator cell_for_actor(Actor*);
      void               set_dirty(const char*);
      void               layout(const Size& sz);
      void               on_attached_destroy(const Ps::DestroyEvent&);

    public:
      GridLayout*  inst = 0;
      CellList     cells;
      bool         dirty = true;
    };

    GridLayout::Impl::Impl(GridLayout* inst)
      : inst(inst)
    {
      ;
    }

    CellList::iterator GridLayout::Impl::cell_for_actor(Ps::Sg::Actor* a)
    {
      return std::find_if(begin(cells), end(cells),
        [&](GridLayoutCell& c) {
          return c.attach == a;
      });
    }

    void GridLayout::Impl::set_dirty(const char*)
    {
      this->dirty = true;
    }

    void GridLayout::Impl::layout(const Size& sz)
    {
      GridLayoutMap lmap(cells, sz);
      this->dirty = false;
    }

    void GridLayout::Impl::on_attached_destroy(const Ps::DestroyEvent& ev)
    {
      inst->detach((Actor*)ev.sender());
    }

    GridLayout::GridLayout(Actor* parent, const Rect& geometry)
      : Actor(parent, geometry), impl(new Impl(this))
    {
      ;
    }

    GridLayout::~GridLayout()
    {
      delete impl;
    }

    void GridLayout::attach(Ps::Sg::Actor* actor,
                            size_t x, size_t y,
                            size_t hspan, size_t vspan,
                            Align halign,
                            Align valign)
    {
      assert(impl->cell_for_actor(actor) == end(impl->cells));

      actor->connect(impl, &Impl::on_attached_destroy);

      GridLayoutCell tmp(x, y, hspan, vspan, halign, valign);
      tmp.attach = actor;
      auto it = std::lower_bound(begin(impl->cells), end(impl->cells),
                                 tmp, compare_layout_cells);
      impl->cells.insert(it, tmp);
      
      impl->set_dirty("attach");
    }

    void GridLayout::detach(Ps::Sg::Actor *actor)
    {
      auto it = impl->cell_for_actor(actor);
      assert(it != end(impl->cells));
      impl->cells.erase(it);
      impl->set_dirty("detach");
    }

    void GridLayout::paint()
    {
      if (impl->dirty) {
        impl->layout(size());
      }
      
      Actor::paint();
    }

    void GridLayout::set_geometry(const Ps::Rect &r)
    {
      bool needs_layout = Size(r) != size();

      Actor::set_geometry(r);

      if (needs_layout) {
        impl->set_dirty("set_geometry");
      }
    }
    
  }
}