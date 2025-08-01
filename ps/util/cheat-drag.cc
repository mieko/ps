#include "cheat-drag.hh"

#include <ps/core/defer-delete.hh>

#include <ps/geom/point.hh>

#include <ps/sg/actor.hh>
#include <ps/sg/screen.hh>

#include <ps/input/keyboard.hh>
#include <ps/input/mouse.hh>
#include <ps/input/drag-gesture.hh>

#include <ps/physics/rigid.hh>
#include <ps/physics/space.hh>

#include <Box2D/Box2D.h>


struct CheatDrag::Impl: public ::Ps::EventSink
{
  CheatDrag*          inst;
  Ps::DragGesture*    gesture;
  Ps::Sg::Actor*      parent;
  Ps::Physics::Space* space;
  Ps::Physics::Rigid* rigid;
  Ps::Sg::Actor*      actor;
  b2MouseJoint*       mouse_joint;

  Impl(CheatDrag* inst,
       Ps::DragGesture* gesture,
       Ps::Sg::Actor* parent,
       Ps::Physics::Space* space,
       Ps::Physics::Rigid* rigid,
       Ps::Sg::Actor*);

  void ghostify(bool b);

  void on_drag_start(const Ps::DragGesture::StartEvent& ev);
  void on_drag_motion(const Ps::DragGesture::MotionEvent& ev);
  void on_drag_end(const Ps::DragGesture::EndEvent& ev);
  void on_drag_destroy(const Ps::DestroyEvent& ev);

  void on_key_press(const Ps::Keyboard::KeyPressEvent& ev);
  void on_key_release(const Ps::Keyboard::KeyReleaseEvent& ev);
};

CheatDrag::Impl::Impl(CheatDrag* inst,
                      Ps::DragGesture* gesture,
                      Ps::Sg::Actor* parent,
                      Ps::Physics::Space* space,
                      Ps::Physics::Rigid* rigid,
                      Ps::Sg::Actor* actor)
  : inst(inst), gesture(gesture), parent(parent), space(space), rigid(rigid),
    actor(actor), mouse_joint(0)
{
  assert(space && rigid);
  gesture->connect(this, &Impl::on_drag_start);
  gesture->connect(this, &Impl::on_drag_motion);
  gesture->connect(this, &Impl::on_drag_end);
  gesture->connect(this, &Impl::on_drag_destroy);

  parent->connect(this, &CheatDrag::Impl::on_key_press);
  parent->connect(this, &CheatDrag::Impl::on_key_release);
}

void CheatDrag::Impl::on_drag_destroy(const Ps::DestroyEvent &ev)
{
  defer_delete(inst, "CheatDrag following DragGesture to its death.");
}

void CheatDrag::Impl::on_drag_start(const Ps::DragGesture::StartEvent& ev)
{
  b2MouseJointDef jd;
  jd.bodyA = space->b2_static_body;
  jd.bodyB = rigid->b2_body;

  Ps::Point pp = parent->screen_to_local(ev.pos) * B2_SCALE;

  jd.target = b2Vec2(pp.x(), pp.y());


  jd.maxForce = 1000.0 * rigid->b2_body->GetMass();
  this->mouse_joint = static_cast<b2MouseJoint*>(space->b2_world->CreateJoint(&jd));
  rigid->b2_body->SetAwake(true);

  if (Ps::Keyboard::instance()->modifiers() & Ps::Keyboard::CTRL) {
    ghostify(true);
  }
}

void CheatDrag::Impl::on_drag_motion(const Ps::DragGesture::MotionEvent& ev)
{
  Ps::Point p = parent->screen_to_local(ev.pos) * B2_SCALE;
  mouse_joint->SetTarget(b2Vec2(p.x(), p.y()));
}

void CheatDrag::Impl::on_drag_end(const Ps::DragGesture::EndEvent& ev)
{
  parent->disconnect(this);
  space->b2_world->DestroyJoint(mouse_joint);
  mouse_joint = 0;
  ghostify(false);
}

void CheatDrag::Impl::ghostify(bool b)
{
  if (actor) {
    actor->set_opacity(b ? 0.5 : 1.0);
  }
  rigid->set_suspended(b);
}

void CheatDrag::Impl::on_key_press(const Ps::Keyboard::KeyPressEvent& ev)
{
  ghostify((ev.modifiers & Ps::Keyboard::CTRL));
}

void CheatDrag::Impl::on_key_release(const Ps::Keyboard::KeyReleaseEvent& ev)
{
  ghostify((ev.modifiers & Ps::Keyboard::CTRL));
}

CheatDrag::CheatDrag(Ps::DragGesture* gesture,
                     Ps::Sg::Actor* parent,
                     Ps::Physics::Space* space,
                     Ps::Physics::Rigid* rigid,
                     Ps::Sg::Actor* actor)
 : impl(new Impl(this, gesture, parent, space, rigid, actor))
{
  ;
}

CheatDrag::~CheatDrag()
{
  delete impl;
}
