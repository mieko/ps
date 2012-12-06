#ifndef PS_SVG_RENDER_RENDER_HH
#define PS_SVG_RENDER_RENDER_HH

#include <ps/svg/types/types.hh>
#include <ps/core/event.hh>
#include <ps/geom/rect.hh>

namespace Ps {
  class Pen;
  namespace Svg {
    class GraphicElement;
  }
}

namespace Ps {
  namespace Svg {

    /* RenderInfo gets you rendering information about an object. 
     * It is calculated via a "quickpass" */
    class RenderInfo
    {
    public:
      Rect rect;
      bool has_gradient = 0;
      bool sets_opacity = 0;
    };


    class Render: public Ps::EventSource
    {
    public:
      ps_event(SvgRenderEvent);
      ps_event(BeginEvent, SvgRenderEvent,
               Render&, renderer,
               Pen&,    pen);

      ps_event(FillEvent, SvgRenderEvent,
               Render&,               renderer,
               Pen&,                  pen,
               const GraphicElement&, element);
      
      ps_event(InfoEvent, SvgRenderEvent,
               Render&,           renderer,
               const RenderInfo&, info);

      ps_event(EndEvent, SvgRenderEvent,
               Render&, render,
               Pen&,    pen);

    public:
      Render();

      void render(Pen& ctx, const GraphicElement& element);
      void render(Pen& ctx, const GraphicElement& element, const RenderInfo& br);


      void set_graphical(bool b);
      bool graphical() const;

      static RenderInfo calculate_render_info(const GraphicElement& e,
                                              bool size_only);

      static Transform parent_transform(const GraphicElement& element);
      static Transform absolute_transform(const GraphicElement& element);

      
    private:
      void render_element_impl(Pen& pen,
                               const GraphicElement&,
                               const RenderInfo&);

    private:
      bool m_graphic;

    private:
      Render(const Render&);
      Render& operator=(const Render&);
    };

  }
}

#endif
