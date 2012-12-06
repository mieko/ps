#ifndef PS_CANVAS_PEN_HH
#define PS_CANVAS_PEN_HH

#include PS_PEN_FILE

/* I normally like headers to be self-documenting, but the alternative to
 * doing it this way is require a factory to create a Pen, e.g., Pen::create()
 * would `new' the implementation.
 *
 * The chain works like
 *   Pen < PenImplementation < AbstractPen
 *
 * Where PenImplementation depends on your platform (CairoPen, QuartzPen, etc)
 *
 * The actual methods you want exist in AbstractPen
 * 
 */


namespace Ps {
  class Pen: public PS_PEN
  {
    typedef PS_PEN PenImplementation;

  public:
    Pen()
     : PenImplementation() {}

    Pen(Canvas* canvas)
     : PenImplementation(canvas) {}
  };
}

#endif
