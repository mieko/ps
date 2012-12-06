#include "rigidizer.hh"

#include <ps/physics/rigid.hh>
#include <ps/physics/space.hh>

#include <ps/svg/svg.hh>

#include <ps/geom/point.hh>
#include <ps/geom/rect.hh>
#include <ps/geom/polygon.hh>
#include <ps/geom/triangulate.hh>

#include <Box2D/Box2D.h>

#include <vector>
#include <string>
#include <cmath>

namespace Ps {
  namespace Physics {
    struct Rigidizer::Impl
    {
      Rigidizer*     inst;
      const Svg::GraphicElement&
                     element;
      Svg::Desc      desc;

      b2World*       world;
      Rigid*         rigid;
      b2Body*        body;
      Rect           rect;
      const Mesh2d*  mesh;
      Point          pos;
      bool           sensor;
      Ps::Vec2       shape_offset;


      Impl(Rigidizer* inst,
           const Svg::GraphicElement& element,
           const Svg::Desc& desc)
       : inst(inst), element(element), desc(desc),
         world(0), rigid(0), body(0), rect(),
         mesh(0), sensor(false), shape_offset(0,0) {}

      void create_body();
      void create_shapes();
      void create_outline();
      void create_box();
      void create_circle();
      void create_poly_hull();
      void create_loop_hull();
      void create_polymesh();

      void apply_fixture_properties(b2FixtureDef*);
    };

    void Rigidizer::Impl::create_body()
    {
      if (rigid->b2_body) {
        body = rigid->b2_body;
        return;
      }

      assert(desc.physical);
      assert(! body);

      b2BodyDef bd;
      bd.position.Set(pos.x * B2_SCALE,
                      pos.y * B2_SCALE);
      bd.type = desc.fixed ? b2_staticBody : b2_dynamicBody;

      body = world->CreateBody(&bd);
    }

    void Rigidizer::Impl::create_shapes()
    {
      switch (desc.shape.type) {
        case Svg::DescShape::CIRCLE:  create_circle();         break;
        case Svg::DescShape::BOX:     create_box();            break;
        case Svg::DescShape::HULL:    desc.fixed
                                         ? create_loop_hull()
                                         : create_poly_hull(); break;
        case Svg::DescShape::OUTLINE: desc.fixed
                                         ? create_outline()
                                         : create_polymesh();  break;
      }
    }

    void Rigidizer::Impl::create_outline()
    {
      assert(mesh);
      assert(desc.fixed);

      b2Vec2 translate_left = (-(rect.translated_to(Point(0,0)).center()))
                                * B2_SCALE;
      for (auto& poly: *mesh) {
        std::vector<b2Vec2> points;
        for (auto& vtx: poly) {
          points.push_back(b2Vec2(vtx.x * B2_SCALE,
                                  vtx.y * B2_SCALE)
                            + translate_left
                            + shape_offset);
        }

        b2ChainShape shape;
        shape.CreateLoop(&(points[0]), (int) points.size());

        b2FixtureDef fd;
        fd.shape = &shape;
        apply_fixture_properties(&fd);
        body->CreateFixture(&fd);
      }
    }

    void Rigidizer::Impl::create_polymesh()
    {
      if (mesh->size() == 1 &&
          mesh->front().ccw() && mesh->front().convex()) {
        create_poly_hull();
      }

      b2Vec2 translate_left = (-(rect.translated_to(Point(0,0)).center()))
                                * B2_SCALE;
      Mesh2d polys = mesh->triangulated();
      for (auto& p: polys) {
        assert(p.ccw());
        std::vector<b2Vec2> vertices;

        /* b2 uses reverse-Z-stab you in the face. */
        for (auto& vtx: reversed(p)) {
          vertices.push_back(b2Vec2(vtx.x * B2_SCALE,
                                    vtx.y * B2_SCALE)
                              + translate_left
                              + shape_offset);
        }

        b2PolygonShape shape;
        shape.Set(&vertices[0], (int)vertices.size());

        b2FixtureDef fd;
        fd.shape = &shape;
        apply_fixture_properties(&fd);
        body->CreateFixture(&fd);
      }
    }

    void Rigidizer::Impl::create_loop_hull()
    {
      assert(mesh);
      assert(desc.fixed);
      b2Vec2 translate_left = (-(rect.translated_to(Point(0,0)).center()))
                                * B2_SCALE;
      Polygon hull = mesh->point_cloud().convex_hull();
      assert(hull.ccw());

      std::vector<b2Vec2> vertices;

      for (auto& vtx: reversed(hull)) {
        vertices.push_back(b2Vec2(vtx.x * B2_SCALE,
                                  vtx.y * B2_SCALE)
                            + translate_left
                            + shape_offset);
      }

      b2ChainShape shape;
      shape.CreateLoop(&(vertices[0]), vertices.size());

      b2FixtureDef fd;
      fd.shape = &shape;
      apply_fixture_properties(&fd);
      body->CreateFixture(&fd);
    }

    void Rigidizer::Impl::create_poly_hull()
    {
      assert(mesh);

      b2Vec2 translate_left = (-(rect.translated_to(Point(0,0)).center()))
                                * B2_SCALE;
      Polygon hull;
      if (mesh->size() == 1 &&
          mesh->front().ccw() && mesh->front().convex()) {
        hull = mesh->front();
      } else {
        hull = mesh->point_cloud().convex_hull();
      }
      assert(hull.ccw());

      /* box2d gets iffy about "within epsilon collinear" points. */
      hull =  hull.without_collinear(1.0);

      Mesh2d polys;
      if (hull.size() <= b2_maxPolygonVertices) {
        polys.push_back(hull);
      } else {
        polys = hull.triangulated();
      }

      for (auto& p: polys) {
        assert(p.ccw());

        std::vector<b2Vec2> vertices;
        for (auto& vtx: reversed(p)) {
          vertices.push_back(b2Vec2(vtx.x * B2_SCALE,
                                    vtx.y * B2_SCALE)
                              + translate_left
                              + shape_offset);
        }

        b2PolygonShape shape;
        shape.Set(&vertices[0], vertices.size());

        b2FixtureDef fd;
        fd.shape = &shape;
        apply_fixture_properties(&fd);
        body->CreateFixture(&fd);
      }
    }

    void Rigidizer::Impl::create_box()
    {
      b2PolygonShape shape;

      /* half-width extends */
      Rect r = (rect * B2_SCALE) * 0.5;
      shape.SetAsBox(r.width(), r.height(), shape_offset, 0);

      b2FixtureDef fd;
      fd.shape = &shape;
      apply_fixture_properties(&fd);
      body->CreateFixture(&fd);
    }

    void Rigidizer::Impl::create_circle()
    {
      Float radius = (std::min(rect.width(),
                                rect.height()) / 2.0) * B2_SCALE;
      b2CircleShape shape;
      shape.m_radius = radius;
      shape.m_p = shape_offset;

      b2FixtureDef fd;
      fd.shape = &shape;
      apply_fixture_properties(&fd);

      body->CreateFixture(&fd);
    }

    void Rigidizer::Impl::apply_fixture_properties(b2FixtureDef* fd)
    {
      assert(fd);
      if (! desc.fixed) {
        fd->density = desc.density;
      }
      fd->friction = desc.friction;

      /* Box2D has different defaults for the restitution of dynamic vs static
      * bodies.  If not set explicitly, we don't want to write to it. */
      if (desc.restitution != INFINITY) {
        fd->restitution = desc.restitution;
      }

      fd->filter.categoryBits = desc.collide_flags;
      fd->filter.maskBits = desc.collide_mask;

      if (sensor)
        fd->isSensor = true;
    }




    Rigidizer::Rigidizer(const Svg::GraphicElement& element)
      : impl(new Impl(this, element, element.desc()))
    {
      ;
    }

    Rigidizer::Rigidizer(const Svg::GraphicElement& element,
                         const Ps::Svg::Desc& desc)
      : impl(new Impl(this, element, desc))
    {
      ;
    }

    Rigidizer::~Rigidizer()
    {
      delete impl;
    }


    void Rigidizer::set_sensor(bool b)
    {
      impl->sensor = b;
    }

    bool Rigidizer::sensor() const
    {
      return impl->sensor;
    }

    void Rigidizer::set_shape_offset(const Vec2& v)
    {
      impl->shape_offset = v;
    }

    const Vec2& Rigidizer::shape_offset() const
    {
      return impl->shape_offset;
    }

    void Rigidizer::rigidize_to(Rigid* dst,
                                Space* space,
                                const Rect& bounding_rect,
                                const Mesh2d* mesh)
    {
      assert(space && space->b2_world);

      impl->rigid = dst;
      impl->world = space->b2_world;
      impl->rect = bounding_rect;
      impl->mesh = mesh;
      impl->pos  = impl->rect.center();

      impl->create_body();
      impl->create_shapes();

      if (! dst->b2_body)
        dst->late_init(space, impl->body);
    }

    void Rigidizer::rigidize_to(Rigid* dst,
                                Space* space)
    {
      if (! space) {
        assert(dst->space());
        space = dst->space();
      }

      Svg::Render  render;
      Pen pen;
      Svg::OutlineObserver mesh_observer(render);

      render.render(pen, impl->element);

      rigidize_to(dst, space,
                  mesh_observer.bounding_rect(),
                  &mesh_observer.outline_list());
    }

    Rigid* Rigidizer::rigidize(Space* space,
                              const Rect& bounding_rect,
                              const Mesh2d* mesh)
    {
      Rigid* dst = new Rigid();
      rigidize_to(dst, space, bounding_rect, mesh);
      return dst;
    }

    Rigid* Rigidizer::rigidize(Space* space)
    {
      Rigid* dst = new Rigid();
      rigidize_to(dst, space);
      return dst;
    }


    bool Rigidizer::needs_poly_collection() const
    {
      switch (impl->desc.shape.type) {
        case Svg::DescShape::BOX:
        case Svg::DescShape::CIRCLE:
          return false;
        default:
          return true;
      }
    }

    bool Rigidizer::needs_rigidizing() const
    {
      return impl->desc.physical;
    }
  }
}
