#include "actor.hh"
#include "screen.hh"
#include "clip-manager.hh"
#include "constraint.hh"

#include <ps/geom/matrix4-stack.hh>
#include <ps/geom/polygon.hh>

#include <ps/backend/shader-ref.hh>
#include <ps/backend/texture/texture-ref.hh>

#include <algorithm>
#include <ostream>
#include <cassert>

namespace Ps {
  namespace Sg {

    struct Actor::Impl
    {
      Impl(Actor* inst);

      void mutate();

    public:
      Actor*            inst             = nullptr;
      Screen*           screen           = nullptr;
      Actor*            parent           = nullptr;
      bool              parent_owned     = true;

      Rect              geometry         = Rect::zero();
      bool              visible          = true;
      Float             depth            = 0.0f;
      Float             rotation         = 0.0f;
      Vec2              scale            = Vec2::one();
      Float             opacity          = 1.0f;
      Float             parent_opacity   = 1.0f;

      std::string       name;
      ActorList         children;

      mutable bool      has_cache        = false;
      mutable Rect      cache_box        = Rect::zero();
      mutable Polygon   cache_poly;

      bool              cull_to_screen   = true;
      bool              clip             = false;
      bool              reactive         = true;
      ShaderRef         shader           = ShaderRef::t4f_c4f_v2f();
    };


    Actor::Impl::Impl(Actor* inst)
      : inst(inst)
    {
      ;
    }

    void Actor::Impl::mutate()
    {
      this->has_cache = false;
      for (auto& ch: inst->children()) {
        ch->impl->mutate();
      }
    }

    Actor::Actor(Actor* parent, const Rect& rect)
     : impl(new Impl(this))
    {
      set_actor_name(this->actor_type());
      set_parent(parent);
      set_geometry(rect);

      if (impl->parent) {
        impl->parent_opacity = impl->parent->combined_opacity();
      }

      if (! impl->screen) {
        set_screen(Screen::instance());
      }
    }

    Actor::~Actor()
    {
      if (parent()) {
        set_parent(0);
      }
      
      while (! children().empty()) {
        Actor* kid = impl->children.back();
        assert(kid != nullptr);

        kid->impl->parent = 0;
        if (kid->impl->parent_owned) {
          delete kid;
        }

        assert(kid != nullptr);
        assert(kid == impl->children.back());
        impl->children.pop_back();
      }

      delete impl;
    }

    const std::string& Actor::actor_name() const
    {
      return impl->name;
    }

    void Actor::set_actor_name(const std::string& s)
    {
      impl->name = s;
    }

    bool Actor::visible() const
    {
      return impl->visible;
    }

    void Actor::set_visible(bool b)
    {
      if (b != impl->visible) {
        impl->visible = b;
        impl->mutate();
        update_constraints();
      }
    }

    Rect Actor::geometry() const
    {
      return impl->geometry;
    }

    void Actor::set_geometry(const Rect& r)
    {
      if (r != impl->geometry) {
        impl->geometry = r;
        impl->mutate();
        update_constraints();
      }
    }

    Point Actor::position() const
    {
      return impl->geometry.top_left();
    }

    void Actor::set_position(Point tl)
    {
      set_geometry(impl->geometry.translated_to(tl));
    }

    Size Actor::size() const
    {
      return Size(impl->geometry);
    }

    void Actor::set_size(const Size& sz)
    {
      set_geometry(Rect(impl->geometry.top_left(), sz));
    }

    Point Actor::center() const
    {
      return impl->geometry.center();
    }

    void Actor::set_center(Point p)
    {
      set_geometry(impl->geometry.centered_on(p));
    }

    Point Actor::local_center() const
    {
      return Rect(size()).center();
    }

    Float Actor::rotation() const
    {
      return impl->rotation;
    }

    void Actor::set_rotation(Float a)
    {
      if (impl->rotation != a) {
        impl->rotation = a;
        impl->mutate();
        update_constraints();
      }
    }

    Float Actor::depth() const
    {
      return impl->depth;
    }

    void Actor::set_depth(Float depth)
    {
      if (impl->depth != depth) {
        impl->depth = depth;
        impl->mutate();
        update_constraints();
      }
    }

    Vec2 Actor::scale() const
    {
      return impl->scale;
    }


    void Actor::set_scale(Vec2 sc)
    {
      if (sc != impl->scale) {
        impl->scale = sc;
        impl->mutate();
        update_constraints();
      }
    }

    Float Actor::opacity() const
    {
      return impl->opacity;
    }

    void Actor::set_opacity(Float f)
    {
      if (impl->opacity != f) {
        impl->opacity = f;
        impl->mutate();
        update_constraints();
      }
    }
 
    Float Actor::combined_opacity() const
    {
      return impl->parent_opacity * impl->opacity;
    }

    void Actor::move_to_top()
    {
      ActorList& sibs = siblings();
      ActorList::iterator it = sibs.find(this);
      assert(it != end(sibs));

      sibs.erase(it);
      sibs.push_back(this);
      update_constraints();
    }

    void Actor::move_to_bottom()
    {
      ActorList& sibs = siblings();
      ActorList::iterator it = sibs.find(this);
      assert(it != end(sibs));

      sibs.erase(it);
      sibs.insert(begin(sibs), this);
      update_constraints();
    }

    void Actor::move_above(Actor* below)
    {
      if (! below) {
        move_to_top();
        return;
      }

      ActorList& sibs = siblings();

      ActorList::iterator me = sibs.find(this);
      assert(me != end(sibs));
      sibs.erase(me);

      /* iterator invalidation: careful, gotta re-find. */
      ActorList::iterator other = sibs.find(below);
      assert(other != end(sibs));
      sibs.insert(other + 1, this);
      update_constraints();
    }

    void Actor::move_below(Actor* below)
    {
      if (! below) {
        move_to_bottom();
        return;
      }

      ActorList& sibs = siblings();
      ActorList::iterator me = sibs.find(this);
      assert(me != end(sibs));
      sibs.erase(me);

      ActorList::iterator other = sibs.find(below);
      assert(other != end(sibs));
      sibs.insert(other, this);

      update_constraints();
    }

    bool Actor::cull_to_screen() const
    {
      return impl->cull_to_screen;
    }

    void Actor::set_cull_to_screen(bool b)
    {
      impl->cull_to_screen = b;
    }

    bool Actor::clip() const
    {
      return impl->clip;
    }

    void Actor::set_clip(bool b)
    {
      impl->clip = b;
    }

    ActorList& Actor::children()
    {
      return impl->children;
    }

    const ActorList& Actor::children() const
    {
      return impl->children;
    }

    ActorList& Actor::siblings() const
    {
      assert(parent() != nullptr);
      return parent()->children();
    }

    ActorList Actor::upward_list() const
    {
      ActorList result;
      for (const Actor* a = this; a; a = a->parent()) {
        result.push_back(const_cast<Actor*>(a));
      }

      return result;
    }

    Actor* Actor::find(const std::string& name) const
    {
      auto it = children().find(name);
      return it == end(children()) ? nullptr : *it;
    }

    void Actor::remove(Actor* child)
    {
      assert(child && child->parent() == this);

      ActorList& kids = children();

      ActorList::iterator it = kids.find(child);
      assert(it != end(kids));

      kids.erase(it);

      child->set_screen(0);
      child->impl->parent = 0;
    }

    void Actor::add(Actor* child)
    {
      if (child->parent() == this) {
        return;
      }

      if (child->parent()) {
        child->parent()->remove(child);
      }
      assert(child->parent() == 0);

      children().push_back(child);
      child->impl->parent = this;

      child->set_screen(screen());
    }

    Actor* Actor::parent() const
    {
      return impl->parent;
    }

    void Actor::set_parent(Actor* new_parent)
    {
      if (parent() == new_parent) {
        return;
      }

      if (parent()) {
        parent()->remove(this);
        assert(parent() == 0);
      }

      if (new_parent) {
        new_parent->add(this);
      } else {
        assert(impl->parent == 0);
      }

      update_constraints();
    }

    bool Actor::parent_owned() const
    {
      return impl->parent_owned;
    }

    void Actor::set_parent_owned(bool b)
    {
      impl->parent_owned = b;
    }

    Screen* Actor::screen() const
    {
      return impl->screen;
    }

    void Actor::set_screen(Screen* s)
    {
      if (impl->screen == s) {
        return;
      }

      /* parent will be 0 on the way to destruction */
      if (impl->parent && impl->screen) {
        impl->screen->notify_remove(this);
      }

      impl->screen = s;

      if (impl->screen) {
        impl->screen->notify_add(this);
      }

      for (auto it: children()) {
        it->set_screen(impl->screen);
      }
    }

    bool Actor::reactive() const
    {
      return impl->reactive;
    }

    void Actor::set_reactive(bool b)
    {
      impl->reactive = b;
      update_constraints();
    }

    bool Actor::dispatch(const Ps::Event &ev)
    {
      process_event(ev);
      return ev.stopped();
    }

    void Actor::process_event(const Event& ev)
    {
      ActorList up = upward_list();

      /* capture stage: screen -> actor */
      for (auto it: reversed(up)) {
        it->capture_event(ev);
        if (ev.stopped()) {
          return;
        }
      }

      /* bubble stage: actor->screen */
      for (auto it: up) {
        it->event(ev);
        if (ev.stopped()) {
          return;
        }
      }

      /* Another bubble-style, this time emitting. */
      for (auto it: up) {
        it->emit(ev);
        if (ev.stopped()) {
          return;
        }
      }
    }

    void Actor::capture_event(const Event& ev)
    {
      ;
    }

    void Actor::event(const Event& ev)
    {
      ;
    }

    void Actor::apply_local_transform(Matrix4& m) const
    {
      Size half_size = size() * 0.5f;
      Point pos = position();
      m.translate(pos.x() + half_size.w(),
                  pos.y() + half_size.h(), -depth());

      if (impl->rotation != 0.0f) {
        m.rotate(impl->rotation, 0.0f, 0.0f, 1.0f);
      }

      if (impl->scale != Vec2::one()) {
        m.scale(impl->scale.x(), impl->scale.y(), 1.0f);
      }
      
      m.translate(-half_size.w(), -half_size.h(), 0.0f);
    }

    Ps::Matrix4 Actor::total_transform() const
    {
      Ps::Matrix4 m;
      ActorList ups = upward_list();
      for (auto it: reversed(ups)) {
        it->apply_local_transform(m);
      }
      return m;
    }


    Point Actor::screen_to_local(Point pt) const
    {
      Float x, y, z;
      Matrix4::project(pt.x(), pt.y(), 0,
                      total_transform().inverted(),
                      screen()->projection_matrix(),
                      Rect(screen()->size()),
                      &x, &y, &z);
      return Point(x, y);
    }

    Polygon Actor::screen_polygon(const Matrix4* calc) const
    {
      if (impl->has_cache) {
        return impl->cache_poly;
      }

      Matrix4 m = calc ? *calc : total_transform();
      Polygon p = Polygon(Rect(size()));

      for (auto& vtx: p) {
        Float x, y, z;
        Matrix4::project(vtx.x(), vtx.y(), 0, m,
                        screen()->projection_matrix(),
                        Rect(screen()->size()),
                        &x, &y, &z);
        assert(! isnan(x) && !isnan(y));
        vtx = Point(x, y);
      }

      impl->cache_poly = p;
      impl->cache_box  = p.bounding_rect();
      impl->has_cache  = true;
      return p;
    }

    Rect Actor::screen_aabb(const Matrix4* calc) const
    {
      if (impl->has_cache) {
        return impl->cache_box;
      }

      /* let it prime the cache*/
      screen_polygon(calc);
      assert(impl->has_cache);
      return impl->cache_box;
    }

    void Actor::paint()
    {
      ;
    }

    void Actor::paint_children(Ps::Matrix4Stack& st)
    {
      for (auto it: children()) {
        it->visit(st);
      }
    }


    void Actor::bind_shader(const Ps::Matrix4& mvp) const
    {
      impl->shader.bind();
      impl->shader.bind_mvp(mvp);
      impl->shader.bind_texture(TextureRef::white());
    }

    void Actor::visit(Ps::Matrix4Stack& st)
    {
      if ((! visible()) || opacity() == 0.0f) {
        return;
      }

      st.push();
      apply_local_transform(st.top());

      if (cull_to_screen() &&
          !screen_aabb(&st.top()).intersects(Rect(screen()->size()))) {
        st.pop();
        return;
      }

      Matrix4 projected = screen()->projection_matrix() * st.top();
      bind_shader(projected);

      if (clip()) {
        ClipManager::push(size(), projected);
      }

      paint();
      paint_children(st);

      if (clip()) {
        ClipManager::pop();
      }
      
      st.pop();
    }

    void Actor::update_constraints() const
    {
      emit(Constraint::UpdateEvent());
    }

    void Actor::set_shader(const ShaderRef& shader)
    {
      impl->shader = shader;
    }

    const ShaderRef& Actor::shader() const
    {
      return impl->shader;
    }

    const std::string& Actor::static_actor_type()
    {
      static const std::string r("Ps::Sg::Actor");
      return r;
    }

    const std::string& Actor::actor_type() const
    {
      return static_actor_type();
    }


    /* ActorList */
    ActorList::iterator ActorList::find(const Actor* a)
    {
      return std::find(begin(), end(), a);
    }

    ActorList::const_iterator ActorList::find(const Actor* a) const
    {
      return std::find(begin(), end(), a);
    }

    ActorList::iterator ActorList::find(const std::string& name)
    {
      for (iterator it = begin(); it != end(); ++it) {
        if ((*it)->actor_name() == name) {
          return it;
        }
      }
      return end();
    }

    ActorList::const_iterator ActorList::find(const std::string& name) const
    {
      for (const_iterator it = begin(); it != end(); ++it) {
        if ((*it)->actor_name() == name) {
          return it;
        }
      }
      return end();
    }


    ::std::ostream& operator<<(::std::ostream& os, const Actor* actor)
    {
      if (actor) {
        os << "Actor(" << actor->actor_type()
           << " `" << actor->actor_name() << "')";
      } else {
        os << "Actor(null)";
      }
      return os;
    }

    ::std::ostream& operator<<(::std::ostream& os, const ActorList& al)
    {
      os << "ActorList([" << al.size() << "] ";
      for (auto& it: al) {
        os << it << ", ";
      }
      os << ")";
      return os;
    }
    
  }
}