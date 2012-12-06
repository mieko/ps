#ifndef PS_SG_PAGER_HH
#define PS_SG_PAGER_HH

#include <ps/sg/actor.hh>

namespace Ps {
  namespace Sg {

    typedef Actor PagerPage;
        
    class Pager: public Actor
    {
    public:
      ps_sg_actor(Pager, ::Ps::Sg::Actor, "Ps::Sg::Pager");
      ps_event(PagerEvent, ActorEvent);

      ps_event(PageChangeEvent, PagerEvent,
               PagerPage*, prev,
               PagerPage*, current);

    public:
      enum PagerOrientation {
        PagerOrientationVertical   = 1 << 0,
        PagerOrientationHorizontal = 1 << 1,
      };

    public:
      Pager(Actor* parent, const Rect& geometry);
      virtual ~Pager();


      void             set_orientation(PagerOrientation dir);
      PagerOrientation orientation() const;

      void             set_sensitive_rect(const Rect& r);
      Rect             sensitive_rect() const;

      void             set_drag_threshold(Vec2 threshold);
      Vec2             drag_theshold() const;

      size_t           index_of_page(PagerPage* page) const;
      PagerPage*       page_at_index(size_t i) const;
      size_t           page_count() const;

      PagerPage*       add_page(PagerPage* after = nullptr);
      void             remove_page(PagerPage* page);

      PagerPage*       page() const;
      size_t           page_index() const;

      void             scroll_to_page(PagerPage* page);
      void             scroll_to_page(PagerPage* page, Float t);

    public:
      void             set_geometry(const Rect&);

    private:
      struct Impl;
      Impl* impl;
    };
  }
}

#endif
