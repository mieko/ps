#ifndef PS_BACKEND_PEN_ABSTRACT_PEN_HH
#define PS_BACKEND_PEN_ABSTRACT_PEN_HH

#include <ps/geom/color.hh>
#include <ps/geom/point.hh>
#include <ps/geom/rect.hh>
#include <ps/geom/matrix4.hh>
#include <ps/geom/polygon.hh>
#include <ps/geom/poly-convert.hh>

#include <ps/canvas/types.hh>
#include <ps/canvas/annotated-poly.hh>

namespace Ps {
  class Canvas;
  class Gradient;
}

namespace Ps {
  namespace Backend {
    
    class AbstractPen: public EventSource, public EventSink
    {
    public:
      ps_event(PenEvent);
      ps_event(FillEvent, PenEvent,
               AbstractPen*, pen);
      ps_event(StrokeEvent, PenEvent,
               AbstractPen*, pen);

    public:
      enum MeshTranslation {
        MESH_TRANSLATION_NONE,
        MESH_TRANSLATION_USER_TO_DEVICE,
        MESH_TRANSLATION_DEVICE_TO_USER
      };


    public:
      AbstractPen();
      AbstractPen(Canvas* canvas);
      virtual ~AbstractPen();

    public:
      virtual bool     has_current_point() const = 0;
      virtual Point    current_point() const = 0;

      virtual Paint*   current_paint() const = 0;

      virtual void     new_path() = 0;    
      virtual void     close_path() = 0;

      virtual void     move_to(Point) = 0;
      virtual void     rel_move_to(Point);

      virtual void     line_to(Point) = 0;
      virtual void     rel_line_to(Point);

      virtual void     curve_to(Point c1, Point c2, Point p) = 0;
      virtual void     rel_curve_to(Point c1, Point c2, Point p);

      virtual Matrix4  get_transform() const = 0;
      virtual void     transform(const Matrix4&) = 0;

      virtual void     translate(Point d);
      virtual void     scale(Float x, Float y);
      virtual void     rotate(Float a);

      virtual Canvas*  canvas() const = 0;

      virtual void     save() = 0;
      virtual void     restore() = 0;
      virtual void     flush() = 0;

      virtual void     set_source(const Paint& paint) = 0;

      virtual void     fill(bool preserve = false) = 0;
      virtual void     stroke(bool preserve = false) = 0;

      virtual Mesh2d   path_to_mesh2d(Float tolerance,
                                      MeshTranslation trans,
                                      bool include_closed) const = 0;

      virtual AnnotatedPoly
                       path_to_annotated_poly_fill() const;
      virtual AnnotatedPoly
                       path_to_annotated_poly_stroke() const;


      virtual void     set_tolerance(Float t);
      virtual Float    tolerance() const;

      virtual void     push_group() = 0;
      virtual void     pop_group_and_paint(Float alpha=1.0) = 0;

      virtual void     polyline(const Polygon& p);
      virtual void     polygon(const Polygon& p);
      virtual void     rectangle(const Rect& r);
      virtual void     ellipse(Point center, Float rx, Float ry) = 0;
      virtual void     ellipse(const Rect& r);

    };

    inline AbstractPen::AbstractPen()
    {
      ;
    }

    inline AbstractPen::AbstractPen(Canvas*)
    {
      ;
    }

    inline AbstractPen::~AbstractPen()
    {
      ;
    }
  }
}

#endif

