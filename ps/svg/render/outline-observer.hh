#ifndef PS_SVG_RENDER_OUTLINE_OBSERVER_HH
#define PS_SVG_RENDER_OUTLINE_OBSERVER_HH

#include <ps/geom/polygon.hh>
#include <ps/geom/rect.hh>
#include <ps/ext/clipper/clipper.hpp>
#include <ps/canvas/pen.hh>
#include <ps/svg/render/render.hh>

namespace Ps {
  namespace Svg {

    class Render;

    class OutlineObserver: public ::Ps::EventSink
    {
    public:
      OutlineObserver(Render& pen);
      virtual ~OutlineObserver();

      const Mesh2d& outline_list() const;
      Rect          bounding_rect() const;

    private:
      virtual void on_render_begin(const Render::BeginEvent&);
      virtual void on_render_info(const Render::InfoEvent&);
      virtual void on_render_fill(const Render::FillEvent&);
      virtual void on_render_end(const Render::EndEvent&);
      
      Rect                  rect;
      Mesh2d                outline_list_;
      ClipperLib::Polygons  running_poly;
    };

  }
}

#endif
