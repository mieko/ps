#ifndef PS_SG_DRAW_VBO_HH
#define PS_SG_DRAW_VBO_HH

#include <ps/geom/color.hh>
#include <ps/geom/polygon.hh>
#include <ps/canvas/annotated-poly.hh>

/*
 * DrawVbo converts paths in AnnotatedPolyList format, triangulates them, and 
 * draws them.
 *
 * Once created, the DrawVbo can be reused as many times as you want.
 */

namespace Ps {
  namespace Sg {

    class DrawVbo
    {
    public:
      explicit DrawVbo(const AnnotatedPolyList&,
                       Float alpha = 1.0f);

      virtual ~DrawVbo();

      void   set_dirty(bool b = true);
      bool   dirty() const;
      void   paint();

    private:
      DrawVbo(const DrawVbo&) = delete;
      DrawVbo& operator=(const DrawVbo&) = delete;

    private:
      struct Impl;
      Impl*  impl;
    };

    
  }
}

#endif

