#include "abstract-pen.hh"

namespace Ps {
  namespace Backend {


    void AbstractPen::rel_move_to(Point p)
    {
      move_to(current_point() + p);
    }

    void AbstractPen::rel_line_to(Point p)
    {
      line_to(current_point() + p);
    }
    
    void AbstractPen::rel_curve_to(Point c1, Point c2, Point p)
    {
      Point c = current_point();
      curve_to(c + c1, c + c2, c + p);
    }

    void AbstractPen::translate(Point d)
    {
      transform(Matrix4().translated(d));
    }

    void AbstractPen::scale(Float x, Float y)
    {
      transform(Matrix4().scaled(x, y, 1.0));
    }

    void AbstractPen::rotate(Float a)
    {
      transform(Matrix4().rotated(a));
    }

    void AbstractPen::set_tolerance(Float t)
    {
      ;
    }

    Float AbstractPen::tolerance() const
    {
      return 0.0;
    }


    void AbstractPen::polyline(const Polygon& p)
    {
      if (p.empty())
        return;

      if (! has_current_point()) {
        move_to(p[0]);
      }

      for (auto& vtx: p)
        line_to(vtx);
    }

    void AbstractPen::polygon(const Polygon& p)
    {
      polyline(p);
      close_path();
    }

    void AbstractPen::rectangle(const Rect& r)
    {
      move_to(r.top_left());
      line_to(r.top_right());
      line_to(r.bottom_right());
      line_to(r.bottom_left());
      close_path();
    }

    void AbstractPen::ellipse(const Rect& r)
    {
      ellipse(r.center(), r.width() * 0.5, r.height() * 0.5);
    }


    namespace {
      Color get_color(const Paint& p)
      {
        Color c = Color::white();
        if (p.paint_type == Paint::PAINT_TYPE_SOLID) {
          c = ((SolidPaint*) &p)->color;
        } else if (p.paint_type == Paint::PAINT_TYPE_GRADIENT) {
          D.warn("%: don't know how to gradient, using first stop.",
                 "AbstractPen::path_to_annotated_poly/get_color");
          Gradient* g = (Gradient*) &p;
          if (g->stops.size() > 0) {
            c = g->stops[0].color;
          }
        } else {
          D.warn("%: Don't know how to handle paint type",
                 "AbstractPen::path_to_annotated_poly/get_color");
        }
        return c;
      }
    }

    AnnotatedPoly AbstractPen::path_to_annotated_poly_stroke() const
    {
      Color c = get_color(*current_paint());
      return AnnotatedPoly(AnnotatedPoly::STROKE, c,
                           path_to_mesh2d(0.0, MESH_TRANSLATION_USER_TO_DEVICE, true));

    }

    AnnotatedPoly AbstractPen::path_to_annotated_poly_fill() const
    {
      Color c = get_color(*current_paint());
      return AnnotatedPoly(AnnotatedPoly::FILL, c,
                           path_to_mesh2d(0.0, MESH_TRANSLATION_USER_TO_DEVICE, false));

    }
  }
}