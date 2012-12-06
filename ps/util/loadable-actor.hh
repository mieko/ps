#ifndef PS_LOADABLE_ACTOR_HH
#define PS_LOADABLE_ACTOR_HH

#include <ps/sg/texture.hh>
#include <ps/svg/types/desc.hh>

namespace Ps {

  namespace Physics {
    class Space;
    class Rigid;
  }

  namespace Svg {
    class GraphicElement;
  }

  class LoadableActor: public Sg::Texture
  {
  public:
    LoadableActor(Sg::Actor* parent,
                  const Ps::Svg::GraphicElement&,
                  Physics::Space* space);

    LoadableActor(Sg::Actor* parent,
                  const Ps::Svg::GraphicElement&,
                  Physics::Space* space,
                  const Ps::Svg::Desc& desc);

    LoadableActor(Sg::Actor* parent,
                  const Ps::Svg::GraphicElement&,
                  Physics::Space* space,
                  Svg::DescRender::Type renderer);

    ~LoadableActor();

    void             paint();
    Physics::Rigid*  rigid();

  private:
    struct Impl;
    Impl*  impl;
  };

}

#endif
