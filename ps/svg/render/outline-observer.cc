#include "outline-observer.hh"

#include "render.hh"

#include <ps/svg/dom/graphic-element.hh>
#include <ps/canvas/pen.hh>

namespace Ps {
  namespace Svg {

    OutlineObserver::OutlineObserver(Render& render)
    {
      render.connect(this, &OutlineObserver::on_render_begin);
      render.connect(this, &OutlineObserver::on_render_info);      
      render.connect(this, &OutlineObserver::on_render_end);
      render.connect(this, &OutlineObserver::on_render_fill);
    }

    OutlineObserver::~OutlineObserver()
    {
      ;
    }

    const Mesh2d& OutlineObserver::outline_list() const
    {
      return outline_list_;
    }

    Rect OutlineObserver::bounding_rect() const
    {
      return this->rect;
    }

    void OutlineObserver::on_render_begin(const Render::BeginEvent &)
    {
      this->running_poly.clear();
      this->outline_list_.clear();
      this->rect = Rect();
    }

    void OutlineObserver::on_render_info(const Render::InfoEvent& ev)
    {
      D.log("RENDER INFO");
      this->rect = ev.info.rect;
    }


    void OutlineObserver::on_render_fill(const Render::FillEvent& ev)
    {
      Pen& p = ev.pen;
      
      ClipperLib::Polygons tmp;
      Mesh2d mesh = p.path_to_mesh2d(ev.element.desc().simplify,
                                     Pen::MESH_TRANSLATION_USER_TO_DEVICE, false);
      for (auto& poly: mesh) {
        tmp.push_back(PolyConvert::polygon_to_clipper(poly));
      }

      ClipperLib::Clipper c;
      c.AddPolygons(this->running_poly, ClipperLib::ptSubject);
      c.AddPolygons(tmp, ClipperLib::ptClip);

      ClipperLib::Polygons out;
      c.Execute(ClipperLib::ctUnion, out,
                ClipperLib::pftNonZero,
                ClipperLib::pftNonZero);
      this->running_poly = out;
    }


    void OutlineObserver::on_render_end(const Render::EndEvent& ev)
    {
      this->outline_list_ = PolyConvert::clipper_to_mesh2d(this->running_poly);
      this->running_poly.clear();
    }
  }
}
