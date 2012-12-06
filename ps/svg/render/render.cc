#include "render.hh"
#include "path-walker.hh"

#include <ps/svg/types/fill-stroke.hh>
#include <ps/svg/dom/graphic-element.hh>
#include <ps/svg/dom/gradient.hh>
#include <ps/svg/dom/shape-element.hh>
#include <ps/svg/dom/layer-element.hh>
#include <ps/svg/dom/document.hh>

#include <ps/canvas/pen.hh>
#include <ps/canvas/types.hh>

#include <stack>

namespace Ps {
  namespace Svg {
    namespace {

      void apply_gradient(Pen& pen,
                          Svg::Paint& paint,
                          Float ext_alpha,
                          const Svg::GraphicElement& element,
                          Svg::Gradient& gradient)
      {
        Ps::Gradient* pattern = 0;
        if (RadialGradient* rg = dynamic_cast<RadialGradient*>(&gradient)) {
          pattern = new Ps::Gradient(Ps::Gradient::radial_gradient(rg->cx, rg->cy, 0,
                                                                   rg->fx, rg->fy, rg->r));
        } else if (Svg::LinearGradient* lg = dynamic_cast<Svg::LinearGradient*>(&gradient)) {
          pattern = new Ps::Gradient(Ps::Gradient::linear_gradient(lg->x1, lg->y1, lg->x2, lg->y2));
        }

        assert(pattern != 0);

        /* Add all stops in xlink:href'd references. */
        Gradient* xg = &gradient;
        do {
          for (auto& stop: xg->stops) {
            Float offset = stop.offset;
            Ps::Color color = Ps::Color(stop.stop_color.r(),
                                        stop.stop_color.g(),
                                        stop.stop_color.b(),
                                        stop.stop_opacity * ext_alpha);
            Ps::GradientColorStop gcs(offset, color);

            pattern->stops.push_back(gcs);
          }
          xg = dynamic_cast<Gradient*>(xg->xlink_href.resolve(&element));
        } while (xg != 0);

        pattern->matrix = gradient.gradient_transform;
        pattern->matrix.invert();
        pen.set_source(*pattern);
        pen.fill(true);
        delete pattern;

      }

      void apply_paint(Pen& pen,
                       Svg::Paint paint,
                       Float ext_alpha,
                       const Svg::GraphicElement& e)
      {
        switch (paint.type) {
          case Svg::Paint::NONE:
            return;

          case Svg::Paint::CURRENT_COLOR:
          case Svg::Paint::COLOR: {
            /* currentColor implies a reference to the element's
             * "color" property */
            const Color& c = paint.type == Svg::Paint::COLOR ? paint.color
                                                             : e.resolve(e.color);
            Float obj_a = e.resolve(e.opacity);
            Float a = obj_a * ext_alpha;

            Ps::SolidPaint pattern = Ps::SolidPaint(Ps::Color(c.r()*a, c.g()*a,
                                                              c.b()*a, a));
            pen.set_source(pattern);
            pen.fill(true);
          }

          case Svg::Paint::URI: {
            Gradient* g = dynamic_cast<Gradient*>(paint.uri.resolve(&e));
            if (g) {
              apply_gradient(pen, paint, ext_alpha, e, *g);
            }
          }
        }
      }


      void calculate_render_info_impl(const GraphicElement& e,
                                      Pen& pen,
                                      RenderInfo* render_info,
                                      bool size_only,
                                      bool top = true)
      {
        assert(render_info);

        /* The most important optimization of the renderer: */
        if (size_only && top && ! e.declared_size().empty()) {
          render_info->rect = Rect(e.declared_size());
          return;
        }

        pen.save();

        if (top) {
          pen.transform(Render::parent_transform(e));
        }
        pen.transform(e.transform());

        if (const ShapeElement* shape = dynamic_cast<const ShapeElement*>(&e)) {
          assert(! e.is_container());

          PathWalker::draw_path(pen, shape->to_path());

          /* I originally used the path/fill_extents method.  For certain paths
           * (which I've only seen 3-4 times over a few thousand objects), cairo
           * returns a grossly incorrect rect.  I did not want to bring in any
           * of the geometry code into this file, but the Mesh2d version
           * extracts the paths back from Cairo and calculates its own bounding
           * rect, which is correct.
           *
           * We can't aggressively simplify here because it also defines
           * our drawing box. 
           */
          Mesh2d mesh = pen.path_to_mesh2d(0.5, Pen::MESH_TRANSLATION_USER_TO_DEVICE, true);
          for (auto poly: mesh) {
            const Rect& ur = poly.bounding_rect();
            Rect rounded = Rect(Point(floor(ur.left()), floor(ur.top())),
                                Point(ceil(ur.right()), ceil(ur.bottom())));

            render_info->rect = render_info->rect + rounded;
          }

          /* calculate extra info */
          if (shape->resolve(shape->fill_paint).type == Paint::URI) {
            render_info->has_gradient = true;
          }

          pen.new_path();

        } else {
          assert(e.is_container());

          /* Layers have a known size (same as document).
           * We patch that through, but still have to recurse to get gradient
           * info.*/
          if (dynamic_cast<const LayerElement*>(&e)
              || dynamic_cast<const Document*>(&e)) {
            render_info->rect += Rect(Size(ceil(e.doc->width),
                                           ceil(e.doc->height)));
          }

          for (auto kid: e.children()) {
            GraphicElement* gkid = dynamic_cast<GraphicElement*>(&(*kid));
            assert(gkid);
            calculate_render_info_impl(*gkid, pen, render_info, size_only, false);
          }
        }
        pen.restore();
      }
    }

    Render::Render()
     : m_graphic(true)
    {
      ;
    }

    void Render::set_graphical(bool b)
    {
      this->m_graphic = b;
    }

    bool Render::graphical() const
    {
      return this->m_graphic;
    }

    RenderInfo Render::calculate_render_info(const GraphicElement& element,
                                                  bool size_only)
    {
      RenderInfo result;
      Pen pen;
      calculate_render_info_impl(element, pen, &result, size_only, true);
      return result;
    }



    void Render::render(Pen& pen, const GraphicElement& element)
    {
      this->render(pen,
                   element,
                   calculate_render_info(element, false));
    }

    void Render::render(Pen& pen,
                             const GraphicElement& element,
                             const RenderInfo& render_info)
    {
      assert(! render_info.rect.empty());
      emit(BeginEvent(*this, pen));
      emit(InfoEvent(*this, render_info));

      /* To get an accurate layout, we have to walk up the tree
       * transforming. */
      pen.transform(Render::parent_transform(element));
      pen.translate(Point(-floor(render_info.rect.left()),
                          -floor(render_info.rect.top())));

      /* set the visual tolerance, so we don't get too many billions of 
       * vertices back. */
      Float visual_tolerance = element.desc().visual_tolerance;
      if (visual_tolerance != 0.0 && std::isfinite(visual_tolerance)) {
        pen.set_tolerance(visual_tolerance);
      }
      
      render_element_impl(pen, element, render_info);

      emit(EndEvent(*this, pen));
    }

    /* This is the balls of it.   */
    void Render::render_element_impl(Pen& pen,
                                     const GraphicElement& element,
                                     const RenderInfo& render_info)
    {
      pen.save();

      pen.transform(element.transform());
      if (const ShapeElement* shape
            = dynamic_cast<const ShapeElement*>(&element))
      {
        PathWalker::draw_path(pen, shape->to_path());
        if (graphical()) {
          apply_paint(pen,
                      element.resolve(element.fill_paint),
                      element.resolve(element.opacity),
                      element);
          emit(FillEvent(*this, pen, element));
        }
        pen.new_path();
      }

      
      /* Get the fill style and paint it. */
      const ChildList& kids = element.children();
      if (! kids.empty()) {

        if (graphical())
          pen.push_group();

        for (auto& kid: kids) {
          if (GraphicElement* gkid = dynamic_cast<GraphicElement*>(kid)) {
            render_element_impl(pen, *gkid, render_info);
          }
        }

        if (graphical()) {
          Float alpha = element.resolve(element.opacity);
          pen.pop_group_and_paint(alpha);
        }
      }

      pen.restore();
    }

    Transform Render::parent_transform(const GraphicElement& e)
    {
      Matrix4 result;
      std::stack<Matrix4> transform_stack;

      GraphicElement* ptr = dynamic_cast<GraphicElement*>(e.parent);
      while (ptr != 0) {
        transform_stack.push(ptr->transform());
        ptr = dynamic_cast<GraphicElement*>(ptr->parent);
      }

      while (! transform_stack.empty()) {
        result = result * transform_stack.top();
        transform_stack.pop();
      }
      return Transform(result);
    }

    /* The fully transformed matrix of the object. */
    Transform Render::absolute_transform(const GraphicElement& element)
    {
      return Transform(parent_transform(element).mat4 * element.transform().mat4);
    }

  }
}
