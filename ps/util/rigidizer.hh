#ifndef PS_PHYSICS_RIGIDIZER_HH
#define PS_PHYSICS_RIGIDIZER_HH

/* I feel the Rigidizer must be explained.
 *
 * Box2D has a good amount of primitives.  To get decent performance, we must:
 *
 *   A) Hope the level designer marked tricky objects with their proper
 *      "shape", e.g., a hull for complex weirdly-shaped actors.
 *   B) Choose the best primitive when we have options. And,
 *   C) Generate as little geometry as we can, given the primitive we're using.
 *
 * The Rigidizer takes a GraphicElement (e.g., a top-level object), and creates
 * Box2D shapes from it.  Things marked "box", or "circle" are trivial.  A
 * single Box2D shape is created.
 *
 * Hulls are almost as easy, except Box2D has a limit on the number of vertices
 * allowed in a polygon, so these sometimes have to be tesselated.
 *
 * The most magical primitive is b2LoopShape.  They're fast, unbounded, and most
 * importantly, allow us to represent nonconvex, self-intersecting polygons
 * without tringulation.  Because Box2D does swept collisions, we can throw out
 * these line loops without worrying about anything getting through their small
 * borders under normal gameplay scenarios.  Unfortunately, line loops cannot be
 * dynamic (well, they can, but it requires calculating a bunch of mass/moi
 * data by hand, and they still have issues.).  But whenever at all possible,
 * the Rigidizer will use a b2LoopShape.
 *
 * The tricky part is preserving holes, which may be present in the default
 * "shape" property, which is "outline".  b2LoopShape buys us that without even
 * worrying about winding-order/holes (they're just impassible lines, and
 * hopefully the player doesnt find a way "inside".)  For dynamic bodies, we
 * triangulate in a careful order.
 *
 * Basically:
 *  Requested Shape | Dynamic Body     | Static Body
 * ----------------------------------------------------------------------
 *   box            | b2PolygonShape   | b2LoopShape
 *   circle         | b2CircleShape    | b2CircleShape
 *   hull           | b2PolygonShape * | b2LoopShape
 *   outline        | b2PolygonShape * | b2LoopShape
 *                                                (*) Possibly tesselated
 */


#include <string>
#include <ps/geom/point.hh>
#include <ps/svg/types/desc.hh>

class b2FixtureDef;

namespace Ps {
  class Mesh2d;
  class Rect;

  namespace Svg {
    class GraphicElement;
  }

  namespace Physics {
    class Rigid;
    class Space;
  }

  namespace Physics {

    class Rigidizer
    {
    public:
      explicit     Rigidizer(const Svg::GraphicElement&);
                   Rigidizer(const Svg::GraphicElement&,
                             const Svg::Desc& desc);
                  ~Rigidizer();

      Rigid*       rigidize(Space* sp, const Rect& rect,
                            const Mesh2d* mesh);
      Rigid*       rigidize(Space* sp);

      void         set_sensor(bool s);
      bool         sensor() const;

      void         set_shape_offset(const Vec2& v);
      const Vec2&  shape_offset() const;

      bool         needs_poly_collection() const;
      bool         needs_rigidizing() const;

      void         rigidize_to(Rigid* dst,
                               Space* sp,
                               const Rect& rect,
                               const Mesh2d* mesh);
      void         rigidize_to(Rigid* dst, Space* space = 0);

    private:
      Rigidizer(const Rigidizer&) = delete;
      Rigidizer& operator=(const Rigidizer&) = delete;

    private:
      struct Impl;
      Impl*  impl;
    };
  }
}

#endif

