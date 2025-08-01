#ifndef PS_PHYSICS_DEBUG_DRAW_HH
#define PS_PHYSICS_DEBUG_DRAW_HH

#include <ps/ext/box2d/Box2D/Box2D.h>

#include <ps/canvas/pen.hh>

namespace Ps {
  class Matrix;

  namespace Sg {
    class Actor;
  }

  namespace Physics {
    class Space;

    class DebugDraw: public b2Draw, public EventSink
    {
    public:
      DebugDraw(Sg::Actor* actor, Space* space);
      ~DebugDraw();

      void   paint();
      void   transform_in();
      void   transform_out();

      void   DrawCircle(const b2Vec2& center,
                        float32 radius,
                        const b2Color& color);

      void   DrawPolygon(const b2Vec2* vertices,
                        int32 vertexCount,
                        const b2Color& color);

      void   DrawSegment(const b2Vec2& p1,
                        const b2Vec2& p2,
                        const b2Color& color);

      void   DrawSolidCircle(const b2Vec2& center,
                            float32 radius,
                            const b2Vec2& axis,
                            const b2Color& color);

      void   DrawSolidPolygon(const b2Vec2* vertices,
                              int32 vertexCount,
                              const b2Color& color);

      void   DrawTransform(const b2Transform& xf);

      void   DrawPoint(const b2Vec2& p,
                      float32 size,
                      const b2Color& color);
    private:
      void   screen_transform();
      void   set_draw_color_from_b2(const b2Color& c);
      void   draw_circle_path(const b2Vec2& center, float32 radius);
      void   draw_polygon_path(const b2Vec2* vertices, int32 vertexCount);

      Sg::Actor*        actor = nullptr;
      Space*            space = nullptr;
      Pen               pen;
      AnnotatedPolyList annotated_polys;
    };
  }
}

#endif
