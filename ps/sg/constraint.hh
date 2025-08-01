#ifndef PS_SG_CONSTRAINT_HH
#define PS_SG_CONSTRAINT_HH

#include <ps/anim/property.hh>
#include <ps/core/event.hh>
#include <cassert>

namespace Ps {

  /* Constraint: Bind Object Properties
   *
   * A Constraint binds a source and destination property together.
   *
   * Constraints are bound between properties:
   *
   *   Ps::constraint(ps_property(dst, prop), ps_property(src, prop));
   *
   * This will assign dst.prop to src.prop every time src emits 
   * Constraint::UpdateEvent, therefore src must be an active participant in 
   * this scheme.  Ps::Sg::Actor emits this when its geometry or other useful 
   * properties change.
   *
   * Ps::constraint() returns a new heap-allocated object which can manage
   * itself, much like Ps::animate().  If either the source or destination
   * objects are destroyed, the Constraint will delete itself.  See 
   * Ps::DisappearingPtr if you need to hold on to a pointer-to-constraint.
   *
   * Ps::constraint() can take an optional 3rd function argument, which can
   * manipulate the mapping between the source and destination properties.
   * You can think of its signature as:
   *
   *   dst_type fn(const src_type& src);
   * 
   * This allows, for example, offsets to be applied, or properties of different
   * types to be bound, for example:
   *
   *   Ps::constraint(ps_property(a, opacity),
   *                  ps_property(b, position),
   *                  [](const Point& pos) -> Float {
   *                    return pos.x();
   *                  });
   *
   *  This assigns maps a's opacity to b's x coordinate.
   *
   *  Remember that the arguments are in assignment order, 
   *    (a.opacity = b.position)
   *
   *  It is possible that certain constraints can cause a self-recursive loop, 
   *  and Ps makes no attempt to prevent this, for example:
   *
   *  Ps::constraint(ps_property(a, position), 
   *                 ps_property(a, position),
   *                 [](const Point& p) -> Point {
   *                   return p + Vec2(1, 1);
   *                 });
   *
   * Obviously, this constraint can never be satisfied, and will cause an 
   * infinite loop.  The source will re-emit Constraint::UpdateEvent every time 
   * it is assigned.  Ps also makes no attempts to satisfy fighing constraints.
   *
   */

  class Constraint
  {
  public:
    ps_event(UpdateEvent);

  public:
    Constraint();
    virtual ~Constraint();
    virtual void update() = 0;
  };

  namespace Impl {
    /* The default: just assigns dst to src */
    template<typename Tdst, typename Tsrc>
    class ConstraintAssign
    {
    public:
      Tdst operator()(const Tsrc& src)
      {
        return src;
      }
    };
  }

  template<typename Tdst, typename Tsrc,
           typename Fn = Impl::ConstraintAssign<typename Tdst::PropertyType,
                                                typename Tsrc::PropertyType> >
  class BoundConstraint: public Constraint,
                         public Ps::EventSink
  {
  public:
    BoundConstraint(const Tdst& cdst, const Tsrc& csrc, Fn fn = Fn())
     : dst(cdst.clone()), src(csrc.clone()), fn(fn)
    {
      assert(dst && src);
      assert(dst->bound() && src->bound());
      src->bound()->connect(this, &BoundConstraint::on_target_destroy);
      dst->bound()->connect(this, &BoundConstraint::on_target_destroy);
      src->bound()->connect(this, &BoundConstraint::on_update);
    }

    ~BoundConstraint()
    {
      delete dst;      
      delete src;
    }

    void update()
    {
      assert(dst && src);
      dst->set(fn(src->get()));
    }

  private:
    void on_update(const Constraint::UpdateEvent&)
    {
      update();
    }

    void on_target_destroy(const Ps::DestroyEvent&)
    {
      delete this;
    }

  private:
    Tsrc* src;
    Tdst* dst;
    Fn    fn;
  };

  template<typename Tdst, typename Tsrc, typename Fn>
  inline BoundConstraint<Tdst, Tsrc, Fn>*
  constraint(const Tdst& dst, const Tsrc& src, Fn fn = Fn())
  {
    return new BoundConstraint<Tdst, Tsrc, Fn>(dst, src, fn);
  }

  template<typename Tdst, typename Tsrc>
  inline BoundConstraint<Tdst, Tsrc>*
  constraint(const Tdst& dst, const Tsrc& src)
  {
    return new BoundConstraint<Tdst, Tsrc>(dst, src);
  }

}

#endif
