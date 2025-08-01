#ifndef PS_SG_UI_LAYOUT_HH
#define PS_SG_UI_LAYOUT_HH

#include <ps/sg/actor.hh>

namespace Ps {
  namespace Sg {

    class GridLayoutCell;
    class GridLayout: public Actor
    {
    public:
      ps_sg_actor(GridLayout, Actor, "Ps::Sg::GridLayout");

    public:
      enum Align {
        AlignUnspecified = 0,
        AlignLeft,
        AlignCenter,
        AlignRight,

        AlignTop    = AlignLeft,
        AlignBottom = AlignRight
      };

    public:
      GridLayout(Actor* parent, const Rect& geometry);
      ~GridLayout();

      void attach(Actor* actor,
                  size_t x, size_t y,
                  size_t hspan = 1, size_t vspan = 1,
                  Align halign = AlignUnspecified,
                  Align valign = AlignUnspecified);
      
      void detach(Actor* actor);

    public:
      virtual void paint() override;
      virtual void set_geometry(const Rect&) override;

    private:
      struct Impl;
      Impl*  impl;
    };


    class GridLayoutCell
    {
    public:
      GridLayoutCell(size_t x,
                     size_t y,
                     size_t hspan = 1,
                     size_t vspan = 1,
                     GridLayout::Align halign = GridLayout::AlignUnspecified,
                     GridLayout::Align valign = GridLayout::AlignUnspecified)
        : x(x), y(y), hspan(hspan), vspan(vspan), halign(halign), valign(valign)
      {
        ;
      }

    public:
      size_t x                 = 0;
      size_t y                 = 0;
      size_t hspan             = 1;
      size_t vspan             = 1;
      GridLayout::Align halign = GridLayout::AlignUnspecified;
      GridLayout::Align valign = GridLayout::AlignUnspecified;
      Rect   geometry          = Rect::zero();
      Actor* attach            = nullptr;
    };
    
  }
}

#endif
