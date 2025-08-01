#ifdef PS_PEN_CAIRO

#include "cairo-pen.hh"
#include <ps/canvas/canvas.hh>
#include <ps/canvas/types.hh>

#include <cstddef>
#include <cairo/cairo.h>

namespace Ps {
  namespace Backend {
    namespace {
      void translate(cairo_t* pen, AbstractPen::MeshTranslation tr, double* x, double* y)
      {
        switch (tr) {
          case AbstractPen::MESH_TRANSLATION_NONE:
            break;
          case AbstractPen::MESH_TRANSLATION_DEVICE_TO_USER:
            cairo_device_to_user(pen, x, y);
            break;
          case AbstractPen::MESH_TRANSLATION_USER_TO_DEVICE:
            cairo_user_to_device(pen, x, y);
            break;
        }
      }

      Mesh2d cairo_to_mesh2d(cairo_t* cr,
                             Float tolerance,
                             AbstractPen::MeshTranslation tr,
                             bool include_closed)
      {
        Mesh2d result;

        cairo_save(cr);
        if (tolerance != 0.0) {
          cairo_set_tolerance(cr, tolerance);
        }
        /* FIXME */
        cairo_path_t* path = cairo_copy_path(cr);
        cairo_restore(cr);

        for (int i = 0; i != path->num_data; i += path->data[i].header.length) {
          cairo_path_data_t* data = &path->data[i];
          switch (data->header.type) {
            case CAIRO_PATH_MOVE_TO:
              translate(cr, tr, &data[1].point.x, &data[1].point.y);
              result.push_back(Polygon());
              result.back().push_back(Point(data[1].point.x, data[1].point.y));
              break;
            case CAIRO_PATH_LINE_TO:
              translate(cr, tr, &data[1].point.x, &data[1].point.y);
              result.back().push_back(Point(data[1].point.x, data[1].point.y));
              break;
            case CAIRO_PATH_CURVE_TO:
              translate(cr, tr, &data[1].point.x, &data[1].point.y);
              translate(cr, tr, &data[2].point.x, &data[2].point.y);
              translate(cr, tr, &data[3].point.x, &data[3].point.y);

              result.back().push_back(Point(data[1].point.x, data[1].point.y));
              result.back().push_back(Point(data[2].point.x, data[2].point.y));
              result.back().push_back(Point(data[3].point.x, data[3].point.y));
              break;
            case CAIRO_PATH_CLOSE_PATH:
              if (include_closed) {
                result.back().push_back(result.back().front());
              }

              break;
          }
        }

        cairo_path_destroy(path);
        return result;
      }
    }


    struct CairoPen::Impl
    {
      Impl(CairoPen* inst)
       : inst(inst),
         current_paint(new SolidPaint(Color::black()))
      {
        ;
      }

      CairoPen*         inst          = nullptr;
      Canvas*           surface       = nullptr;
      cairo_t*          cr            = nullptr;
      cairo_surface_t*  cr_surface    = nullptr;
      Paint*            current_paint = nullptr;
    };

    Canvas* CairoPen::canvas() const
    {
      return impl->surface;
    }

    cairo_t* CairoPen::cairo_context() const
    {
      return impl->cr;
    }

    CairoPen::CairoPen()
      : impl(new Impl(this))
    {
      impl->cr_surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 5, 5);
      impl->cr = cairo_create(impl->cr_surface);
    }

    CairoPen::CairoPen(Canvas* surf)
     : AbstractPen(surf), impl(new Impl(this))
    {
      impl->surface = surf;

      assert(surf->format() == Canvas::FORMAT_ARGB8888);

      impl->cr_surface = cairo_image_surface_create_for_data(surf->data(),
                                                             CAIRO_FORMAT_ARGB32,
                                                             surf->size().w,
                                                             surf->size().h,
                                                             surf->byte_stride());
      assert(impl->cr_surface);
      impl->cr = cairo_create(impl->cr_surface);
      assert(impl->cr);      
    }

    CairoPen::~CairoPen()
    {
      cairo_surface_destroy(impl->cr_surface);
      cairo_destroy(impl->cr);

      delete impl->current_paint;
      delete impl;
    }

    void CairoPen::set_source(const Paint& paint)
    {    
      if (paint.paint_type == Paint::PAINT_TYPE_SOLID) {
        set_source_color(((SolidPaint*)&paint)->color);
      } else if (paint.paint_type == Paint::PAINT_TYPE_GRADIENT) {
        set_source_gradient(*(Gradient*)&paint);
      }
    }

    void CairoPen::set_source_color(const Color& c)
    {
      delete impl->current_paint;
      impl->current_paint = new SolidPaint(c);
      
      cairo_set_source_rgba(impl->cr, c.r(), c.g(), c.b(), c.a());
    }

    void CairoPen::set_source_gradient(const Gradient& g)
    {
      delete impl->current_paint;
      impl->current_paint = g.clone();
      
      cairo_pattern_t* r = 0;
      if (g.gradient_type == Gradient::GRADIENT_TYPE_RADIAL) {
        r = cairo_pattern_create_radial(g.radial.cx0, g.radial.cy0, g.radial.r0,
                                        g.radial.cx0, g.radial.cy1, g.radial.r1);
      } else {
        assert(g.gradient_type == Gradient::GRADIENT_TYPE_LINEAR);
        r = cairo_pattern_create_linear(g.linear.x1, g.linear.y1,
                                        g.linear.x2, g.linear.y2);
      }

      for (auto& stop: g.stops) {
        cairo_pattern_add_color_stop_rgba(r, stop.offset,
                                          stop.color.r(), stop.color.g(),
                                          stop.color.b(), stop.color.a());
      }

      cairo_matrix_t m;
      cairo_matrix_init(&m, g.matrix.xx, g.matrix.yx,
                            g.matrix.xy, g.matrix.yy,
                            g.matrix.xw, g.matrix.yw);
      cairo_pattern_set_matrix(r, &m);
      cairo_set_source(impl->cr, r);
      cairo_pattern_destroy(r);
    }

    void CairoPen::push_group()
    {
      cairo_push_group(impl->cr);
    }
    
    void CairoPen::pop_group_and_paint(Float alpha)
    {
      cairo_pop_group_to_source(impl->cr);
      if (alpha == 1.0) {
        cairo_paint(impl->cr);
      } else {
        cairo_paint_with_alpha(impl->cr, alpha);
      }
    }

    void CairoPen::set_tolerance(Float t)
    {
      cairo_set_tolerance(impl->cr, t);
    }

    Float CairoPen::tolerance() const
    {
      return cairo_get_tolerance(impl->cr);
    }

    void CairoPen::new_path()
    {
      cairo_new_path(impl->cr);
    }

    void CairoPen::close_path()
    {
      cairo_close_path(impl->cr);
    }

    bool CairoPen::has_current_point() const
    {
      return cairo_has_current_point(impl->cr);
    }


    Point CairoPen::current_point() const
    {
      assert(has_current_point());
      double x, y;
      cairo_get_current_point(impl->cr, &x, &y);
      return Point(x, y);
    }

    Paint* CairoPen::current_paint() const
    {
      return impl->current_paint;
    }


    void CairoPen::move_to(Point p)
    {
      cairo_move_to(impl->cr, p.x, p.y);
    }

    void CairoPen::line_to(Point p)
    {
      cairo_line_to(impl->cr, p.x, p.y);
    }

    void CairoPen::curve_to(Point c1, Point c2, Point p)
    {
      cairo_curve_to(impl->cr, c1.x, c1.y, c2.x, c2.y, p.x, p.y);
    }

    void CairoPen::rectangle(const Rect& r)
    {
      cairo_rectangle(impl->cr, r.x(), r.y(), r.width(), r.height());
    }

    void CairoPen::ellipse(Point center, Float rx, Float ry)
    {
      double d1, d2;
      cairo_get_current_point(impl->cr, &d1, &d2);

      cairo_save(impl->cr);
      cairo_translate(impl->cr, center.x, center.y);
      cairo_scale(impl->cr, rx, ry);
      cairo_arc(impl->cr, 0, 0, 1.0, 0.0, 2 * PI);
      cairo_restore(impl->cr);

      cairo_move_to(impl->cr, d1, d2);
    }

    void CairoPen::ellipse(const Rect& r)
    {
      Point center = r.center();
      cairo_save(impl->cr);
      cairo_translate(impl->cr, center.x, center.y);
      cairo_scale(impl->cr, r.width() * 0.5, r.height() * 0.5);
      cairo_arc(impl->cr, 0.0, 0.0, 1.0, 0.0, 2 * PI);
      cairo_restore(impl->cr);
    }

    void CairoPen::fill(bool preserve)
    {
      emit(FillEvent(this));
      if (preserve) {
        cairo_fill_preserve(impl->cr);
      } else {
        cairo_fill(impl->cr);
      }

      if (! preserve) {
        new_path();
      }
    }

    void CairoPen::stroke(bool preserve)
    {
      emit(StrokeEvent(this));
      if (preserve) {
        cairo_stroke_preserve(impl->cr);
      } else {
        cairo_stroke(impl->cr);
      }
    }

    void CairoPen::transform(const Matrix4& m)
    {
      cairo_matrix_t mat;
      mat.xx = m.xx; mat.yx = m.yx;
      mat.xy = m.xy; mat.yy = m.yy;
      mat.x0 = m.xw; mat.y0 = m.yw;
      cairo_transform(impl->cr, &mat);
    }

    Matrix4 CairoPen::get_transform() const
    {
      cairo_matrix_t cm;
      cairo_get_matrix(impl->cr, &cm);
      return Matrix4(cm.xx, cm.yx, cm.xy, cm.yy, cm.x0, cm.y0);
    }

    void CairoPen::scale(Float x, Float y)
    {
      cairo_scale(impl->cr, x, y);
    }

    void CairoPen::scale(Float xy)
    {
      cairo_scale(impl->cr, xy, xy);
    }

    void CairoPen::translate(Point p)
    {
      cairo_translate(impl->cr, p.x, p.y);
    }

    void CairoPen::rotate(Float angle_r)
    {
      cairo_rotate(impl->cr, angle_r);
    }

    Point CairoPen::user_to_device(Point pt)
    {
      double x = pt.x, y = pt.y;
      cairo_user_to_device(impl->cr, &x, &y);
      return Point(x,y);
    }

    Point CairoPen::device_to_user(Point pt)
    {
      double x = pt.x, y = pt.y;
      cairo_device_to_user(impl->cr, &x, &y);
      return Point(x,y);
    }

    void CairoPen::save()
    {
      cairo_save(impl->cr);
    }

    void CairoPen::restore()
    {
      cairo_restore(impl->cr);
    }

    Mesh2d CairoPen::path_to_mesh2d(Float tolerance,
                                    MeshTranslation trans,
                                    bool include_closed) const
    {
      return cairo_to_mesh2d(impl->cr, tolerance, trans, include_closed);
    }

    void CairoPen::flush()
    {
      cairo_surface_flush(impl->cr_surface);
    }

  }
}

#endif
