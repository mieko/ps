#include "../physics/debug-draw.hh"
#include "../physics/rigid.hh"
#include "../physics/space.hh"

#include <ps/geom/color.hh>
#include <ps/sg/draw-vbo.hh>
#include <ps/sg/screen.hh>

namespace Ps {
  namespace Physics {

    DebugDraw::DebugDraw(Sg::Actor* actor, Space* space)
    : b2Draw(), actor(actor), space(space), pen()
    {
      space->b2_world->SetDebugDraw(this);
      SetFlags(e_shapeBit | e_jointBit | e_aabbBit |
               e_pairBit | e_centerOfMassBit);

      pen.set_tolerance(2.0);
      pen.connect(this, [&](const Pen::FillEvent&){
        annotated_polys.push_back(pen.path_to_annotated_poly_fill());
      });

      pen.connect(this, [&](const Pen::StrokeEvent&){
        annotated_polys.push_back(pen.path_to_annotated_poly_stroke());
      });
    }

    void DebugDraw::set_draw_color_from_b2(const b2Color& c)
    {
      pen.set_source_color(Color(c.r, c.g, c.b, 0.4));
    }

    void DebugDraw::draw_circle_path(const b2Vec2& center,
                                          float32 radius)
    {
      pen.ellipse(Point(center.x, center.y), radius, radius);
    }

    void DebugDraw::draw_polygon_path(const b2Vec2* vertices,
                                          int32 vertexCount)
    {
      Polygon p;
      for (int i = 0; i != vertexCount; ++i) {
        p.push_back(Point(vertices[i].x, vertices[i].y));
      }
      pen.polygon(p);
    }


    DebugDraw::~DebugDraw()
    {
      this->space->b2_world->SetDebugDraw(0);
    }

    void DebugDraw::transform_in() {
      pen.save();
      pen.scale(B2_INVSCALE, B2_INVSCALE);
    }

    void DebugDraw::transform_out()
    {
      pen.restore();
    }

    void DebugDraw::paint()
    {
      transform_in();
      space->b2_world->DrawDebugData();
      Sg::DrawVbo(annotated_polys).paint();
      annotated_polys.clear();
      transform_out();
    }

    void DebugDraw::DrawCircle(const b2Vec2& center,
                                    float32 radius,
                                    const b2Color& color)
    {
      draw_circle_path(center, radius);
      set_draw_color_from_b2(color);
      pen.stroke();
    }

    void DebugDraw::DrawSolidCircle(const b2Vec2& center,
                                        float32 radius,
                                        const b2Vec2& axis,
                                        const b2Color& color)
    {
      draw_circle_path(center, radius);
      set_draw_color_from_b2(color);
      pen.fill();

      b2Vec2 p = center+radius*axis;
      pen.move_to(Point(center.x, center.y));
      pen.line_to(Point(p.x, p.y));
      pen.set_source_color(Color(1.0, 1.0, 1.0));
      pen.stroke();
    }

    void DebugDraw::DrawPolygon(const b2Vec2* vertices,
                                    int32 vertexCount,
                                    const b2Color& color)
    {
      draw_polygon_path(vertices, vertexCount);
      set_draw_color_from_b2(color);
      pen.stroke();
    }

    void DebugDraw::DrawSolidPolygon(const b2Vec2* vertices,
                                          int32 vertexCount,
                                          const b2Color& color)
    {
      draw_polygon_path(vertices, vertexCount);
      set_draw_color_from_b2(color);
      pen.fill(true);

      pen.set_source_color(Color::black());
      pen.stroke();
    }

    void DebugDraw::DrawSegment(const b2Vec2& p1,
                                const b2Vec2& p2,
                                const b2Color& color)
    {
      pen.move_to(Point(p1.x, p1.y));
      pen.line_to(Point(p2.x, p2.y));
      set_draw_color_from_b2(color);
      pen.stroke();
    }


    void DebugDraw::DrawTransform(const b2Transform& xf)
    {
      const float32 k_axis_scale = 0.005 * B2_INVSCALE;
      b2Vec2 p1 = xf.p;
      b2Vec2 p2 = p1 + k_axis_scale * xf.q.GetXAxis();
      b2Vec2 p3 = p1 + k_axis_scale * xf.q.GetYAxis();

      pen.set_source_color(Color(1.0, 0.0, 0.0));
      pen.move_to(Point(p1.x, p1.y));
      pen.line_to(Point(p2.x, p2.y));
      pen.stroke();

      pen.set_source_color(Color(0.0, 1.0, 0.0));
      pen.move_to(Point(p1.x, p1.y));
      pen.line_to(Point(p3.x, p3.y));
      pen.stroke();
    }
  }
}
