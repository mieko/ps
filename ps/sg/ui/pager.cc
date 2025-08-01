#include "pager.hh"

#include <vector>
#include <algorithm>

#include <ps/input/touch.hh>
#include <ps/input/drag-gesture.hh>
#include <ps/core/clock.hh>
#include <ps/core/disappearing-ptr.hh>
#include <ps/anim/anim.hh>

namespace Ps {
  namespace Sg {

    struct Pager::Impl: public Ps::EventSink
    {
      Impl(Pager* inst)
        : inst(inst) {}

      /* Component choosers for horizontal and vertical */
      bool         hor() const;
      Float&       comp_xr(Point& p) const;
      Float        comp_x(Point p) const;
      Float        comp_w(const Size& sz) const;
      Float        comp_h(const Size& sz) const;
      
      void         on_touch_start(const Touch::StartEvent&);
      void         on_drag_start(const DragGesture::StartEvent&);
      void         on_drag_motion(const DragGesture::MotionEvent&);
      void         on_drag_end(const DragGesture::EndEvent&);

      void         on_animation_complete(const EmitAction::EmitActionEvent& ev);

      Point        min_point() const;
      Point        resist(Point p) const;
      void         layout_pages();

      PagerPage*   page_for_offset(Point p) const;

    public:
      Pager*                     inst           = nullptr;
      Actor*                     world          = nullptr;

      Vec2                       rubber         = Vec2(0.33f, 0.33f);
      Vec2                       flick_dist     = Vec2(25.0f, 25.0f);
      Float                      flick_timeout  = 0.20f;
      Float                      fast_scroll_t  = 0.33f;
      Float                      slow_scroll_t  = 0.33f;

      Rect                       sensitive_rect = Rect::zero();
      Vec2                       drag_threshold = Vec2::zero();

      Point                      start_off      = Point::zero();
      Float                      start_time     = 0.0f;

      /* axis_lock follows orientation */
      Pager::PagerOrientation    orientation    = Pager::PagerOrientationHorizontal;
      Vec2                       axis_lock      = Vec2(1.0f, 0.0f);

      std::vector<PagerPage*>    pages;
      PagerPage*                 selected_page  = nullptr;
      PagerPage*                 last_page      = nullptr;

      DisappearingPtr<Animation> animation;
    };

    inline bool Pager::Impl::hor() const
    {
      return orientation == PagerOrientationHorizontal;
    }

    inline Float& Pager::Impl::comp_xr(Point& p) const
    {
      return hor() ? p.x() : p.y();
    }

    inline Float Pager::Impl::comp_x(Point p) const
    {
      return hor() ? p.x() : p.y();
    }

    inline Float Pager::Impl::comp_w(const Size& sz) const
    {
      return hor() ? sz.width() : sz.height();
    }

    inline Float Pager::Impl::comp_h(const Size& sz) const
    {
      return hor() ? sz.height() : sz.width();
    }

    void Pager::Impl::on_touch_start(const Touch::StartEvent& ev)
    {
      delete animation;

      Point pos = inst->screen_to_local(ev.pos);
      if (sensitive_rect.empty() || sensitive_rect.includes(pos)) {
        DragGesture* drag = new DragGesture(ev);
        drag->set_threshold(drag_threshold);
        drag->connect(this, &Impl::on_drag_start);
        drag->connect(this, &Impl::on_drag_motion);
        drag->connect(this, &Impl::on_drag_end);
      }
    }


    void Pager::Impl::on_drag_start(const DragGesture::StartEvent& ev)
    {
      start_off = world->position();
      start_time = Clock::instance()->time();
    }

    void Pager::Impl::on_drag_motion(const DragGesture::MotionEvent& ev)
    {
      if (pages.empty()) {
        return;
      }

      DragGesture* drag = (DragGesture*) ev.sender();
      Point pos = inst->screen_to_local(ev.pos);

      if (sensitive_rect.empty() || sensitive_rect.includes(pos)) {
        Vec2 delta = ev.pos - drag->start_position();
        world->set_position(resist(start_off + delta));
      }
    }

    void Pager::Impl::on_drag_end(const DragGesture::EndEvent& ev)
    {
      if (pages.empty()) {
        return;
      }
      
      DragGesture* drag = (DragGesture*) ev.sender();
      Point start_pos = drag->start_position();
      Vec2 eff_worldpos = world->position();

      Float scroll_t = slow_scroll_t;
      
      if (std::fabs(comp_x(ev.pos) - comp_x(start_pos)) > comp_x(flick_dist)
            && Clock::instance()->time() - start_time < flick_timeout) {
        scroll_t = fast_scroll_t;

        /* We give a "half screen+" credit for fast flicks.  From a stationary
         * position to scroll, this flips a screen, and in more complicated 
         * situations, like when the flick crossed the "next" element, it does
         * something reasonable.
         */
        
        if (comp_x(ev.pos) > comp_x(start_pos)) {
          comp_xr(eff_worldpos) += comp_w(inst->size()) * 0.51f;
        } else {
          comp_xr(eff_worldpos) -= comp_w(inst->size()) * 0.51f;
        }
      }

      inst->scroll_to_page(page_for_offset(eff_worldpos), scroll_t);
    }

    void Pager::Impl::on_animation_complete(const EmitAction::EmitActionEvent& ev)
    {
      if (last_page != selected_page) {
        inst->emit(Pager::PageChangeEvent(last_page, selected_page));
      }
    }


    Point Pager::Impl::min_point() const
    {
      Size sz(inst->size() - world->size());
      return Point(sz.w(), sz.h());
    }

    Point Pager::Impl::resist(Point proposed) const
    {
      Point mp       = min_point();

      Point p(proposed);

      if (p.x() > 0) {
        p.set_x(p.x() * rubber.x());
      } else if (p.x() < mp.x()) {
        p.set_x(mp.x() - ((mp.x() - p.x()) * rubber.x()));
      }

      if (p.y() > 0) {
        p.set_y(p.y() * rubber.y());
      } else if (p.y() < mp.y()) {
        p.set_y(mp.y() - ((mp.y() - p.y()) * rubber.y()));
      }

      return p * axis_lock;
    }
    

    void Pager::Impl::layout_pages()
    {
      if (hor()) {
        world->set_size(Size(pages.size() * inst->size().width(),
                             inst->size().height()));
      } else {
        world->set_size(Size(inst->size().width(),
                             pages.size() * inst->size().height()));

      }

      for (size_t i = 0; i != pages.size(); ++i) {
        if (hor()) {
          pages[i]->set_geometry(Rect(Point(i * inst->size().width(), 0),
                                      inst->size()));
        } else {
          pages[i]->set_geometry(Rect(Point(0, i * inst->size().height()),
                                      inst->size()));

        }
      }
    }

    PagerPage* Pager::Impl::page_for_offset(Ps::Point p) const
    {
      if (pages.empty()) {
        return nullptr;
      }

      if (comp_x(p) > 0) {
        return pages.front();
      } else if (comp_x(p) < comp_x(min_point())) {
        return pages.back();
      } else {
        Float woff = (-comp_x(p)) + (comp_w(inst->size()) * 0.5f);
        size_t idx = woff / comp_w(inst->size());
        assert(idx >= 0 && idx < pages.size());
        return pages[idx];
      }
    }

    Pager::Pager(Actor* parent, const Rect& geometry)
     : Actor(parent, geometry), impl(new Impl(this))
    {
      impl->world = new Actor(this, Rect(size()));
      set_clip(true);

      impl->world->connect(impl, &Impl::on_touch_start);
    }

    Pager::~Pager()
    {
      delete impl;
    }

    size_t Pager::index_of_page(PagerPage* page) const
    {
      auto it = std::find(begin(impl->pages), end(impl->pages), page);
      assert(it != end(impl->pages));
      return it - begin(impl->pages);
    }

    PagerPage* Pager::page_at_index(size_t i) const
    {
      assert(i < impl->pages.size());
      return impl->pages[i];
    }

    size_t Pager::page_count() const
    {
      return impl->pages.size();
    }

    PagerPage* Pager::add_page(PagerPage* after)
    {
      PagerPage* p = new PagerPage(impl->world, Rect(size()));
      
      auto pos = end(impl->pages);
      if (after) {
        pos = begin(impl->pages) + index_of_page(after);
      }
      impl->pages.insert(pos, p);


      impl->layout_pages();

      if (impl->selected_page == nullptr)
        impl->selected_page = p;
      
      return p;
    }

    void Pager::remove_page(Ps::Sg::PagerPage* page)
    {
      size_t idx = index_of_page(page);

      if (page == impl->selected_page) {
        if (idx + 1 < page_count()) {
          scroll_to_page(impl->pages[idx+1]);
        } else if (idx > 0) {
          scroll_to_page(impl->pages[idx-1]);
        } else {
          assert(page_count() == 0);
          impl->selected_page = nullptr;
        }
      }

      delete impl->pages[idx];
      impl->pages.erase(begin(impl->pages) + idx);
      impl->layout_pages();
    }

    PagerPage* Pager::page() const
    {
      return impl->selected_page;
    }

    size_t Pager::page_index() const
    {
      return index_of_page(page());
    }

    void Pager::scroll_to_page(PagerPage* page, Float t)
    {
      assert(page != nullptr);
      using namespace Ps::Anim;

      impl->last_page     = impl->selected_page;
      impl->selected_page = page;

      delete impl->animation;
      impl->animation
        = animate(seq(over(t, curve(ExpoEaseOut(),
                                    move_to(impl->world, -(page->position())))),
                      emit_action(impl, &Impl::on_animation_complete)));
    }

    void Pager::scroll_to_page(Ps::Sg::PagerPage* page)
    {
      scroll_to_page(page, impl->fast_scroll_t);
    }

    void Pager::set_orientation(PagerOrientation dir)
    {
      impl->orientation = dir;
      impl->axis_lock = (dir == PagerOrientationHorizontal
                             ? Vec2(1.0f, 0.0f) : Vec2(0.0f, 1.0f));
      impl->layout_pages();
    }

    Pager::PagerOrientation Pager::orientation() const
    {
      return impl->orientation;
    }

    void Pager::set_sensitive_rect(const Rect& r)
    {
      impl->sensitive_rect = r;
    }

    Rect Pager::sensitive_rect() const
    {
      return impl->sensitive_rect;
    }

    void Pager::set_drag_threshold(Vec2 threshold)
    {
      impl->drag_threshold = threshold;
    }

    Vec2 Pager::drag_theshold() const
    {
      return impl->drag_threshold;
    }

    void Pager::set_geometry(const Rect& r)
    {
      bool need_layout = Size(r) != size();
      Actor::set_geometry(r);

      if (need_layout) {
        impl->layout_pages();
      }
    }

  }
}