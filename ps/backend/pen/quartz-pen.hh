#ifdef PS_PEN_QUARTZ

#ifndef PS_BACKEND_PEN_QUARTZ_PEN_HH
#define PS_BACKEND_PEN_QUARTZ_PEN_HH

#include "abstract-pen.hh"

namespace Ps {
  namespace Backend {
    class QuartzPen: public AbstractPen
    {
    public:
      static std::string name()
      {
        return "QuartzPen";
      }

    public:
      QuartzPen();
      QuartzPen(Canvas* surface);
      ~QuartzPen();


      Paint* current_paint() const override;
      void   paint();
      
      void set_source(const Ps::Paint &paint) override;
      void set_source_color(const Color& c);
      void set_source_gradient(const Gradient& g);

      void fill(bool preserve = false) override;
      void stroke(bool preserve = false) override;
      void flush() override;

      bool  has_current_point() const override;
      Point current_point() const override;

      void move_to(Point point) override;
      void line_to(Point point) override;
      void curve_to(Point c1, Point c2, Point p) override;
      void ellipse(Point p, Float rx, Float ry) override;

      void rectangle(const Rect& r) override;

      void save() override;
      void restore() override;

      void new_path() override;
      void close_path() override;

      Canvas* canvas() const override;

      void     transform(const Matrix4&) override;
      Matrix4  get_transform() const override;


      void     rotate(Float a) override;

      void     push_group() override;
      void     pop_group_and_paint(Float alpha = 1.0) override;

      Mesh2d   path_to_mesh2d(Float tolerance,
                              MeshTranslation trans,
                              bool include_closed) const override;


    private:
      struct Impl;
      Impl* impl;
    };
  }
}

#endif

#endif