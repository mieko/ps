#ifndef PS_SG_ACTOR_HH
#define PS_SG_ACTOR_HH

#include <ps/geom/point.hh>
#include <ps/geom/size.hh>
#include <ps/geom/rect.hh>
#include <ps/geom/polygon.hh>
#include <ps/core/event.hh>

#include <string>
#include <map>
#include <vector>
#include <iosfwd>

namespace Ps {
  class Polygon;
  class Matrix4;
  class Matrix4Stack;

  namespace Sg {
    class ActorList;
    class Shader;
    class Screen;
    class Batch;
    class BatchKey;
  }
}


namespace Ps {
  namespace Sg {

    class Actor: public EventSource,
                 public EventSink
    {
    public:
      ps_event(ActorEvent);
      ps_event(CombinedOpacityEvent, ActorEvent,
               Float, combined_opacity);

    public:
      explicit                   Actor(Actor* parent,
                                       const Rect& rect = Rect::zero());
      virtual                    ~Actor();
      
      virtual const std::string& actor_name() const;
      virtual void               set_actor_name(const std::string& s);

      virtual bool               visible() const;
      virtual void               set_visible(bool b);

      virtual Rect               geometry() const;
      virtual void               set_geometry(const Rect& r);

      virtual Point              position() const final;
      virtual void               set_position(Point p) final;

      virtual Size               size() const final;
      virtual void               set_size(const Size& size) final;

      virtual Point              center() const final;
      virtual void               set_center(Point p) final;

      virtual Point              local_center() const final;

      virtual Float              rotation() const;
      virtual void               set_rotation(Float a);

      virtual Float              depth() const;
      virtual void               set_depth(Float depth);

      virtual Vec2               scale() const;
      virtual void               set_scale(Vec2 sc);

      virtual Float              opacity() const;
      virtual void               set_opacity(Float f);

      virtual Float              combined_opacity() const;

      virtual void               move_to_top();
      virtual void               move_to_bottom();
      virtual void               move_above(Actor* below);
      virtual void               move_below(Actor* below);

      virtual bool               cull_to_screen() const;
      virtual void               set_cull_to_screen(bool b);

      virtual bool               clip() const;
      virtual void               set_clip(bool b);

      virtual       ActorList&   children();
      virtual const ActorList&   children() const;
      virtual ActorList&         siblings() const;
      virtual ActorList          upward_list() const;

      virtual void               add(Actor* child);
      virtual void               remove(Actor* child);
      virtual Actor*             find(const std::string&) const;

      virtual Actor*             parent() const;
      virtual void               set_parent(Actor* parent);

      virtual bool               parent_owned() const;
      virtual void               set_parent_owned(bool);

      virtual Screen*            screen() const;
      virtual void               set_screen(Screen* s);

      virtual bool               reactive() const;
      virtual void               set_reactive(bool b);

    public:
      virtual bool               dispatch(const Event& ev);

    protected:
      virtual void               process_event(const Event& ev);
      virtual void               capture_event(const Event& ev);
      virtual void               event(const Event& ev);

    public:
      virtual void               apply_local_transform(Ps::Matrix4&) const;
      virtual Ps::Matrix4        total_transform() const;
      virtual Point              screen_to_local(Point) const;
      virtual Polygon            screen_polygon(const Matrix4* = 0) const;
      virtual Rect               screen_aabb(const Matrix4* = 0) const;

      virtual const Shader&      shader() const;
      virtual void               set_shader(const Shader& shader);

      virtual void               bind_shader(const Ps::Matrix4& mvp) const;

      virtual void               visit(Ps::Matrix4Stack&);
      virtual void               paint();
      virtual void               paint_children(Ps::Matrix4Stack&);

      #if PS_ENABLE_BATCH
      virtual bool               can_batch() const;
      virtual BatchKey           batch_key() const;
      virtual void               batch_append(Batch& batch,
                                              Ps::Matrix4Stack& mat4);
      virtual size_t             batch_vert_size() const;
      #endif

    public:
      static const std::string&  static_actor_type();
      virtual const std::string& actor_type() const;

    private:
      Actor(const Actor&) = delete;

    private:
      struct Impl;
      Impl*  impl;
    };

    /* ActorList */
    class ActorList: public ::std::vector<Actor*>
    {
    public:
      iterator       find(const Actor*);
      const_iterator find(const Actor*) const;

      iterator       find(const std::string& name);
      const_iterator find(const std::string& name) const;
    };

    ::std::ostream& operator<<(::std::ostream&, const Actor*);
    ::std::ostream& operator<<(::std::ostream&, const ActorList&);

  }
}


#define ps_sg_actor(T, P, name)                                                \
  inline virtual const std::string& actor_type() const {                       \
    return T::static_actor_type();                                             \
  }                                                                            \
  inline static const std::string& static_actor_type()                         \
  {                                                                            \
    static const std::string r(P::static_actor_type() + " < " name);           \
    return r;                                                                  \
  }


#endif

