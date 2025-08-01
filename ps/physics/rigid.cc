#include "rigid.hh"

#include <ps/geom/point.hh>
#include <ps/geom/rect.hh>
#include <ps/geom/size.hh>

#include "space.hh"

#include <ps/ext/box2d/Box2D/Box2D.h>
#include <cassert>
#include <algorithm>

Ps::Float B2_SCALE   =  (0.0078125f);
Ps::Float B2_INVSCALE = (1.0f / B2_SCALE);

namespace Ps {
  namespace Physics {

    b2Fixture* ContactEvent::other_fixture(Rigid* me) const
    {
      b2Body* l = contact->GetFixtureA()->GetBody();
      return l == me->b2_body ? contact->GetFixtureB()
                  : contact->GetFixtureA();
    }

    b2Fixture* ContactEvent::this_fixture(Rigid* me) const
    {
      b2Body* l = contact->GetFixtureA()->GetBody();
      return l == me->b2_body ? contact->GetFixtureA()
                  : contact->GetFixtureB();
    }

    Rigid::Rigid(Space* space, b2Body* b)
      : b2_body(0), space_(0), datat(0), datap(0)
    {
      late_init(space, b);
    }

    Rigid::Rigid()
    : b2_body(0), space_(0), datat(0), datap(0)
    {
      ;
    }

    Rigid::~Rigid()
    {
      if (space_) {
        space_->remove_rigid(this);
      }

      if (b2_body) {
        b2_body->GetWorld()->DestroyBody(b2_body);
      }
    }

    void Rigid::late_init(Space* sp, b2Body* b)
    {
      assert(! space_ && !b2_body);
      this->b2_body = b;
      this->space_ = sp;
      set_assoc();
      space()->add_rigid(this);
    }

    void Rigid::set_suspended(bool b)
    {
      assert_init();
      for (b2Fixture* it = b2_body->GetFixtureList(); it; it = it->GetNext()) {
        b2Filter filter_data = it->GetFilterData();
        if (b) {
          filter_data.categoryBits &= ~(1 << 0);
        } else {
          filter_data.categoryBits |= (1 << 0);
        }
        it->SetFilterData(filter_data);
      }
    }

    void Rigid::teleport_center(Point p)
    {
      assert_init();

      b2_body->SetLinearVelocity(b2Vec2(0, 0));
      b2_body->SetTransform(b2Vec2(p.x() * B2_SCALE, p.y() * B2_SCALE),
                                  b2_body->GetAngle());

      b2_body->SetAwake(true);
    }

    Point Rigid::center() const
    {
      assert_init();
      b2Vec2 p = b2_body->GetPosition();
      return Point(p.x, p.y) * B2_INVSCALE;
    }

    Space* Rigid::space() const
    {
      assert_init();
      return this->space_;
    }

    void Rigid::set_assoc()
    {
      assert_init();
      b2_body->SetUserData(this);
    }

    Rigid* Rigid::get_assoc(b2Body* b2_body)
    {
      return static_cast<Rigid*>(b2_body->GetUserData());
    }

    void Rigid::assert_init() const
    {
      assert(this->space_ != 0 && this->b2_body != 0);
    }

    void Rigid::set_data_generic(const std::type_info* typ, void* v)
    {
      this->datat = typ;
      this->datap = v;
    }

    void* Rigid::data_generic(const std::type_info* typ) const
    {
      assert(this->datat == 0 || this->datat == typ);
      return this->datap;
    }

  }
}

