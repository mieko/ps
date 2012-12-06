#include "loadable-actor.hh"

#include <ps/svg/dom/graphic-element.hh>
#include <ps/svg/render/render.hh>
#include <ps/svg/render/outline-observer.hh>

#include <ps/physics/rigid.hh>
#include <ps/physics/space.hh>

#include <ps/util/rigidizer.hh>

#include <ps/canvas/pen.hh>

#include <cmath>
#include <ps/sg/draw-vbo.hh>

namespace Ps {

  struct LoadableActor::Impl: public ::Ps::EventSink
  {
    LoadableActor*             inst;
    const Svg::GraphicElement& element;
    Physics::Rigid*            rigid;
    Svg::Desc                  desc;
    Sg::DrawVbo*               render_list;

    Impl(LoadableActor* inst,
         const Svg::GraphicElement& element, const Svg::Desc& desc)
      : inst(inst), element(element),
        rigid(0), desc(desc), render_list(0)
    {}

    void init(Physics::Space* sp);

    Svg::DescRender::Type
    determine_renderer(const Svg::RenderInfo& extra_info) const;

    void on_body_move(const Physics::BodyMoveEvent&);
  };

  void LoadableActor::Impl::init(Physics::Space* space)
  {
    using Ps::Svg::Render;
    using Ps::Svg::RenderInfo;
    using Ps::Svg::OutlineObserver;
    const Svg::GraphicElement& elem = this->element;


    RenderInfo render_info = Render::calculate_render_info(elem, false);

    const Rect& geometry = render_info.rect;
    inst->set_size(Size(geometry));
    inst->set_center(geometry.center());
    inst->set_actor_name(elem.id);
    inst->set_depth(elem.desc().depth);

    rigid = new Physics::Rigid();
    rigid->connect(this, &LoadableActor::Impl::on_body_move);

    Render         render;

    /* Now we decide what renderer we're using... */
    Pen* pen = 0;
    AnnotatedPolyList polys;

    Svg::DescRender::Type rspec = determine_renderer(render_info);

    if (rspec == Svg::DescRender::RASTER) {
      inst->set_surface_size(Size(geometry));
      pen = inst->create_pen();
    } else {
      pen = new Pen();
    }

    OutlineObserver outline_observer(render);

    if (rspec == Svg::DescRender::GL) {
      pen->connect(inst, [&](const Pen::FillEvent&) {
        polys.push_back(pen->path_to_annotated_poly_fill());
      });
      pen->connect(inst, [&](const Pen::StrokeEvent&) {
        polys.push_back(pen->path_to_annotated_poly_stroke());
      });
    }


    /* where all the magic happens */
    render.render(*pen, elem, render_info);

    if (rspec != Svg::DescRender::RASTER) {
      delete pen;
    } else {
      inst->done(pen);
    }

    if (rspec == Svg::DescRender::GL) {
      this->render_list = new Sg::DrawVbo(polys);
    }

    Physics::Rigidizer rigidizer(elem);
    if (space && rigidizer.needs_rigidizing()) {
      rigidizer.rigidize_to(rigid, space,
                            outline_observer.bounding_rect(),
                            &outline_observer.outline_list());
    }
  }

  Svg::DescRender::Type
  LoadableActor::Impl::determine_renderer(const Svg::RenderInfo& extra_info)
                                                                          const
  {
    if (desc.render.type != Ps::Svg::DescRender::AUTO)
      return desc.render.type;

    int raster_points = 0;
    int gl_points = 0;

    /* Get the explicit render the user specified, if any. */

    if (desc.render.type == Svg::DescRender::RASTER) {
      raster_points += 100;
    } else if (desc.render.type == Svg::DescRender::GL) {
      gl_points += 100;
    }

    const Rect& rect = extra_info.rect;
    if (rect.area() < (40 * 40)) {
      raster_points += 10;
    } else if (rect.area() > (256 * 256)) {
      gl_points += 20;
    } else if (extra_info.has_gradient) {
      raster_points += 50;
    }

    return raster_points > gl_points
             ? Svg::DescRender::RASTER
             : Svg::DescRender::GL;
  }


  LoadableActor::LoadableActor(Sg::Actor* parent,
                               const Ps::Svg::GraphicElement& elem,
                               Physics::Space* space)
   : Sg::Texture(parent), impl(new Impl(this, elem, elem.desc()))
  {
    impl->init(space);
  }


  LoadableActor::LoadableActor(Sg::Actor* parent,
                               const Ps::Svg::GraphicElement& elem,
                               Physics::Space* space,
                               const Ps::Svg::Desc& desc)
   : Sg::Texture(parent), impl(new Impl(this, elem, desc))
  {
    impl->init(space);
  }

  LoadableActor::LoadableActor(Sg::Actor* parent,
                               const Ps::Svg::GraphicElement& elem,
                               Physics::Space* space,
                               Svg::DescRender::Type rspec)
    : Sg::Texture(parent), impl(new Impl(this, elem, elem.desc()))
  {
    /* overwrite render mode */
    impl->desc.render.type = rspec;
    impl->init(space);
  }

  LoadableActor::~LoadableActor()
  {
    delete impl->rigid;
    delete impl->render_list;
    delete impl;
  }

  void LoadableActor::Impl::on_body_move(const Physics::BodyMoveEvent& ev)
  {
    inst->set_center(ev.pos);
    inst->set_rotation(ev.a);
  }

  void LoadableActor::paint()
  {
    if (impl->render_list) {
      impl->render_list->paint();
    } else {
      Ps::Sg::Texture::paint();
    }
  }

  Physics::Rigid* LoadableActor::rigid()
  {
    return impl->rigid;
  }

}
