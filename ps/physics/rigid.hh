#ifndef PS_PHYSICS_RIGID_HH
#define PS_PHYSICS_RIGID_HH

#include <ps/core/event.hh>
#include <ps/geom/point.hh>
#include <ps/geom/rect.hh>
#include <ps/geom/size.hh>

#include <typeinfo>
#include <vector>

extern Ps::Float B2_SCALE;
extern Ps::Float B2_INVSCALE;

inline void B2_SCALE_SET(Ps::Float f)
{
  B2_SCALE    = f;
  B2_INVSCALE = 1.0 / f;
}

class b2Body;
class b2Shape;
class b2Manifold;
class b2Contact;
class b2ContactImpulse;
class b2Fixture;

namespace Ps {
  namespace Physics {
    class Space;
    class Rigid;

    ps_event(PhysicsEvent);
    ps_event(BodyMoveEvent, PhysicsEvent,
             Point, pos,
             Float, a);

    class ContactEvent: public PhysicsEvent
    {
    public:
      ps_event_methods(ContactEvent, PhysicsEvent);

      b2Contact* contact;

      ContactEvent(b2Contact* contact)
       : contact(contact) {}

      b2Fixture* this_fixture(Rigid* me) const;
      b2Fixture* other_fixture(Rigid* me) const;
    };

    ps_event_pass1(BeginContactEvent, ContactEvent,
                   b2Contact*, contact);


    ps_event_pass1(EndContactEvent, ContactEvent,
                   b2Contact*, contact);

    ps_event(SolveEvent, PhysicsEvent,
             Rigid*, other,
             b2Contact*, contact);

    ps_event_pass2(PreSolveEvent, SolveEvent,
                   Rigid*, other,
                   b2Contact*, contact,
                   const b2Manifold*, old_manifold);

    ps_event_pass2(PostSolveEvent, SolveEvent,
                   Rigid*, other,
                   b2Contact*, contact,
                   const b2ContactImpulse*, impulse);

    class Rigid: public EventSource
    {
    public:
      Rigid(Space* sp, b2Body*);
      Rigid();
      virtual ~Rigid();

      /* Because of box2d's "defs", which don't sit well with initializer lists,
      * the rigid can be created with null space and body, then late_init once
      * everything is constructed  */
      void          late_init(Space* sp, b2Body* b);

      Point         center() const;
      void          teleport_center(Point p);

      void          set_suspended(bool b);
      Space*        space() const;

      b2Body*       b2_body;

      static Rigid* get_assoc(b2Body*);

    public:
      template<typename T>
      void          set_data(T* v);

      template<typename T>
      T*            data() const;

    private:
      Rigid(const Rigid&) = delete;
      Rigid& operator=(const Rigid&) = delete;

    private:
      void          assert_init() const;
      void          set_assoc();

      void          set_data_generic(const std::type_info*, void*);
      void*         data_generic(const std::type_info*) const;

    private:
      Space*                space_;
      std::vector<b2Shape*> shape_handles;
      bool                  suspended_;

      const std::type_info* datat;
      void*                 datap;

    private:
      friend class Space;
    };

    template<typename T>
    inline void Rigid::set_data(T* v)
    {
      return set_data_generic(&typeid(T), v);
    }

    template<typename T>
    inline T* Rigid::data() const
    {
      return static_cast<T*>(data_generic(&typeid(T)));
    }

  }
}

#endif
