#ifndef PS_BACKEND_CANVAS_TYPES_HH
#define PS_BACKEND_CANVAS_TYPES_HH

#include <ps/geom/matrix4.hh>

namespace Ps {
  
  struct GradientColorStop
  {
    Float offset;
    Color color;

    GradientColorStop(Float offset, Color color)
      : offset(offset), color(color) {}
    
    GradientColorStop(const GradientColorStop& rhs)
      : offset(rhs.offset), color(rhs.color) {}
  };

  struct Paint
  {
    enum PaintType {
      PAINT_TYPE_SOLID,
      PAINT_TYPE_GRADIENT,
      PAINT_TYPE_INTERNAL
    } paint_type;

    Paint(PaintType paint_type)
     : paint_type(paint_type) {}

    virtual Paint* clone() const
    {
      return new Paint(*this);
    }
  };

  struct SolidPaint: public Paint
  {
    Color color;

    SolidPaint(const Color& color)
     : Paint(PAINT_TYPE_SOLID), color(color) {}

    virtual SolidPaint* clone() const
    {
      return new SolidPaint(*this);
    }
  };

  struct InternalPaint: public Paint
  {
    void* handle;

    InternalPaint(void* handle)
      : Paint(PAINT_TYPE_INTERNAL), handle(handle) {};

    virtual InternalPaint* clone() const
    {
      return new InternalPaint(*this);
    }
  };


  struct Gradient: public Paint
  {
    enum GradientType {
      GRADIENT_TYPE_LINEAR,
      GRADIENT_TYPE_RADIAL
    } gradient_type;

    union {
      struct {
        Float x1, y1;
        Float x2, y2;
      } linear;
      struct {
        Float cx0, cy0, r0;
        Float cx1, cy1, r1;
      } radial;
    };

    std::vector<GradientColorStop> stops;
    Matrix4                        matrix;

    Gradient(GradientType gradient_type)
     : Paint(PAINT_TYPE_GRADIENT), gradient_type(gradient_type) {}

    Gradient(const Gradient& rhs)
     : Paint(PAINT_TYPE_GRADIENT), gradient_type(rhs.gradient_type)
    {
      if (gradient_type == GRADIENT_TYPE_RADIAL) {
        memcpy(&radial, &rhs.radial, sizeof(rhs.radial));
      } else {
        memcpy(&linear, &rhs.linear, sizeof(rhs.linear));
      }
    }

    virtual Gradient* clone() const
    {
      return new Gradient(*this);
    }

    static Gradient linear_gradient(Float x1, Float y1, Float x2, Float y2)
    {
      Gradient r(GRADIENT_TYPE_LINEAR);
      r.linear.x1 = x1; r.linear.y1 = y1;
      r.linear.x2 = x2; r.linear.y2 = y2;
      return r;
    }

    static Gradient radial_gradient(Float cx0, Float cy0, Float r0,
                                    Float cx1, Float cy1, Float r1)
    {
      Gradient r(GRADIENT_TYPE_RADIAL);
      r.radial.cx0 = cx0; r.radial.cy0 = cy0; r.radial.r0 = r0;
      r.radial.cx1 = cx1; r.radial.cy1 = cy1; r.radial.r1 = r1;
      return r;
    }
  };

}

#endif
