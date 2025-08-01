#include "space.hh"
#include "rigid.hh"

#include <ps/ext/box2d/Box2D/Box2D.h>
#include <ps/ext/box2d/Box2d/Collision/Shapes/b2ChainShape.h>

namespace Ps {
  
  namespace Physics {

    struct Space::DemuxContactListener: b2ContactListener
    {
      void PreSolve(b2Contact*, const b2Manifold*);
      void PostSolve(b2Contact*, const b2ContactImpulse*);
      void BeginContact(b2Contact*);
      void EndContact(b2Contact*);

      inline void get_rigids(b2Contact* c, Rigid** a, Rigid** b)
      {
        b2Body* ba = c->GetFixtureA()->GetBody();
        b2Body* bb = c->GetFixtureB()->GetBody();
        *a = static_cast<Rigid*>(ba->GetUserData());
        *b = static_cast<Rigid*>(bb->GetUserData());
      }
    };

    void Space::DemuxContactListener::PreSolve(b2Contact* contact,
                                               const b2Manifold* old_manifold)
    {
      Rigid* ra;
      Rigid* rb;
      get_rigids(contact, &ra, &rb);

      bool alive = true;
      if (alive && ra) {
        alive = ra->emit(PreSolveEvent(rb, contact, old_manifold));
      }

      if (alive && rb)
        rb->emit(PreSolveEvent(ra, contact, old_manifold));
    }

    void Space::DemuxContactListener::PostSolve(b2Contact* contact,
                                                const b2ContactImpulse* impulse)
    {
      Rigid* ra;
      Rigid* rb;
      get_rigids(contact, &ra, &rb);

      bool alive = true;
      if (ra)
        alive = ra->emit(PostSolveEvent(rb, contact, impulse));

      if (alive && rb)
        rb->emit(PostSolveEvent(ra, contact, impulse));
    }


    void Space::DemuxContactListener::BeginContact(b2Contact* contact)
    {
      Rigid* ra;
      Rigid* rb;
      get_rigids(contact, &ra, &rb);

      bool alive = true;
      if (ra) {
        alive = ra->emit(BeginContactEvent(contact));
      }

      if (alive && rb) {
        rb->emit(BeginContactEvent(contact));
      }
    }

    void Space::DemuxContactListener::EndContact(b2Contact* contact)
    {
      Rigid* ra;
      Rigid* rb;
      get_rigids(contact, &ra, &rb);

      bool alive = true;
      if (ra) {
        alive = ra->emit(EndContactEvent(contact));
      }

      if (alive && rb) {
        rb->emit(EndContactEvent(contact));
      }
    }


    struct QueryCallbackClosest : public b2QueryCallback
    {
      QueryCallbackClosest(Point p)
      : b2QueryCallback(), p(p * B2_SCALE),
        fixture(0) {}

      virtual bool ReportFixture(b2Fixture* fixture_in)
      {
        if (fixture_in->TestPoint( b2Vec2(p.x(), p.y()))) {
          this->fixture = fixture_in;
          return false;
        }
        return true;
      }

      Point p;
      b2Fixture* fixture;
    };


    Space::Space()
      : b2_world(new b2World(b2Vec2(0, 1200.0f * B2_SCALE)))
    {
      b2BodyDef bd;
      this->b2_static_body = this->b2_world->CreateBody(&bd);

      demux = new DemuxContactListener();
      b2_world->SetContactListener(demux);
    }

    Space::~Space()
    {
      for (auto& it: rigids) {
        it->space_ = 0;
        it->disconnect(this);
        delete it;
      }
      delete demux;
      delete b2_world;
    }

    void Space::on_rigid_destroy(const Ps::DestroyEvent& ev)
    {
      Rigid* dead = dynamic_cast<Rigid*>(ev.sender());
      assert(dead);
      remove_rigid(dead);
    }

    void Space::add_rigid(Rigid* rigid)
    {
      rigids.insert(rigid);
    }

    void Space::remove_rigid(Rigid* rigid)
    {
      this->rigids.erase(rigid);
    }

    void Space::step(Float delta)
    {

      b2_world->Step(delta, 10, 10);
      b2_world->ClearForces();

      for (auto& it: rigids) {
        Rigid* rigid = it;

        if (! rigid->b2_body)
          continue;

        if (! rigid->b2_body->IsActive())
          continue;

        Point new_pos = Point(rigid->b2_body->GetPosition().x, rigid->b2_body->GetPosition().y);
        Float new_a = rigid->b2_body->GetAngle();
        rigid->emit(BodyMoveEvent(new_pos * B2_INVSCALE, new_a));
      }
    }

    Rigid* Space::rigid_at_point(Point pt, Size sz)
    {
      Rect r = Rect(sz * 0.5f).centered_on(pt) * B2_SCALE;

      b2AABB aabb;
      aabb.lowerBound = b2Vec2(r.top_left().x(), r.top_left().y());
      aabb.upperBound = b2Vec2(r.bottom_right().x(), r.bottom_right().y());

      QueryCallbackClosest cb(pt);
      b2_world->QueryAABB(&cb, aabb);
      if (cb.fixture) {
        b2Body* body = cb.fixture->GetBody();
        /* If we got a body, it should have an assoc */
        return Rigid::get_assoc(body);
      } else {
        return 0;
      }
    }

    void Space::set_gravity(Vec2 gvec)
    {
      Point scaled = gvec * B2_SCALE;
      b2_world->SetGravity(b2Vec2(scaled.x(), scaled.y()));
    }

    Point Space::gravity() const
    {
      b2Vec2 g = b2_world->GetGravity();
      return Point(g.x, g.y) * B2_INVSCALE;
    }

    void Space::add_borders(Float w, Float h, Float thickness)
    {
      b2BodyDef bd;
      b2Body* body = b2_world->CreateBody(&bd);

      const b2Vec2 points[4] = {
        b2Vec2(-1.0f * B2_SCALE,      (h - 1.0f) * B2_SCALE),
        b2Vec2((w + 1.0f) * B2_SCALE, (h + 1.0f) * B2_SCALE),
        b2Vec2((w + 1.0f) * B2_SCALE,    -1.0f * B2_SCALE),
        b2Vec2(-1.0f * B2_SCALE,         -1.0f * B2_SCALE),
      };
      b2ChainShape loop;
      loop.CreateLoop(points, 4);
      body->CreateFixture(&loop, 0.0f);
    }

    void Space::set_debug_draw(b2Draw* d)
    {
      assert(this->b2_world);
      this->b2_world->SetDebugDraw(d);
    }

  }
}