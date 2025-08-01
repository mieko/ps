#ifndef PS_PHYSICS_SPACE_HH
#define PS_PHYSICS_SPACE_HH

#include <ps/geom/point.hh>
#include <ps/geom/size.hh>

#include <vector>
#include <set>

class b2World;
class b2Body;
class b2Draw;

namespace Ps {
  namespace Physics {

    class Rigid;

    class Space: public EventSource,
                 public EventSink
    {
    public:
      Space();
      ~Space();

      void    step(Float delta);

      void    add_rigid(Rigid* rigid);
      void    remove_rigid(Rigid* rigid);

      Rigid*  swawn_circle(Float radius);

      void    set_gravity(Vec2 gvec);
      Point   gravity() const;

      Rigid*  rigid_at_point(Point screen_pt,
                            Size sz = Size(1.0f, 1.0f));

      void    add_borders(Float w, Float h, Float thickness = 50.0f);
      void    set_debug_draw(b2Draw* d);

    public:
      b2World* b2_world;
      b2Body*  b2_static_body;

    private:
      Space(const Space&) = delete;
      Space& operator=(const Space&) = delete;

    protected:
      void     on_rigid_destroy(const Ps::DestroyEvent&);
      std::set<Rigid*> rigids;

    private:
      friend class Rigid;
      struct DemuxContactListener;
      DemuxContactListener* demux;
    };
  }
}


#endif

