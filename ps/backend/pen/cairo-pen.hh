#ifdef PS_PEN_CAIRO

#ifndef PS_BACKEND_PEN_CAIRO_PEN_HH
#define PS_BACKEND_PEN_CAIRO_PEN_HH

#include "abstract-pen.hh"
#include <ps/canvas/types.hh>


typedef struct _cairo cairo_t;

namespace Ps {
  namespace Backend {
    class CairoPen: public AbstractPen
    {
    public:
      static std::string name() { return "CairoPen"; }

    public:
      CairoPen();

      CairoPen(Canvas* surface);
      virtual ~CairoPen();

    public:
      cairo_t* cairo_context() const;

    public:
      Canvas* canvas() const;

    public:
      void    set_source(const Paint& paint);
      void    set_source_color(const Color& c);
      void    set_source_gradient(const Gradient& g);

      void    push_group();
      void    pop_group_and_paint(Float alpha = 1.0);

      void    set_tolerance(Float t);
      Float   tolerance() const;

      void    new_path();
      void    close_path();

      Point   current_point() const;
      bool    has_current_point() const;


      Paint*  current_paint() const;

      void    move_to(Point p);
      void    line_to(Point p);
      void    curve_to(Point c1, Point c2, Point p);

      void    rectangle(const Rect& r);
      void    ellipse(Point center, Float rx, Float ry);
      void    ellipse(const Rect& r);

      void    fill(bool preserve = false);
      
      void    stroke(bool preserve = false);

      void    transform(const Matrix4& m);
      Matrix4 get_transform() const;

      void    scale(Float x, Float y);
      void    scale(Float zy);
      void    translate(Point p);
      void    rotate(Float angle_r);

      Point   user_to_device(Point pt);
      Point   device_to_user(Point pt);

      void    save();
      void    restore();
      void    flush();


      Mesh2d  path_to_mesh2d(Float tolerance,
                             MeshTranslation trans,
                             bool include_closed) const;


    public:
      void    debug_save();

    private:
      struct Impl;
      Impl*  impl;
    };
  }
}

#endif
#endif
