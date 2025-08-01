#ifndef PS_ANIM_UPDATER_HH
#define PS_ANIM_UPDATER_HH

/*
 * An updater has a `set` method that takes a progress which is normalized 
 * between [0...1) (though values outside of this range are accepted, and can 
 * be used for effects which push underlying properties outside of the range.)
 *
 * Some updaters just modify other updaters, e.g., ReverseUpdater.  Typically,
 * at the bottom will be a PropertyUpdater, which actually changes things which
 * have an effect on the output.
 *
 */

#include "curve.hh"
#include "property.hh"
#include "interpolate.hh"

namespace Ps
{

  class Updater
  {
  public:
    Updater() {}
    virtual            ~Updater() {}
    virtual Updater*   clone() const = 0;
    virtual void       set(Float progress) = 0;

    virtual void       activate() = 0;

  private:
    Updater(const Updater&);
    Updater& operator=(const Updater&);
  };

  
  /* Reverses an updater */
  class ReverseUpdater: public Updater
  {
  public:
    ReverseUpdater(Updater* updater)
     : updater(updater)
    {
      ;
    }

    ~ReverseUpdater()
    {
      delete updater;
    }

    virtual ReverseUpdater* clone() const override
    {
      return new ReverseUpdater(updater->clone());
    }

    virtual void set(Float progress) override
    {
      updater->set(1.0 - progress);
    }

    virtual void activate() override
    {
      updater->activate();
    }

  private:
    Updater* updater = nullptr;
  };

  
  /* Modifies the values passed to 'set' according to a curve. */
  class CurveUpdater: public Updater
  {
  public:
    /* Due to floating point precision, a lot of curves, when fed 1.0, 
     * return a value ever-so-slightly lower than 1.0.  When CurveUpdater
     * detects this, it'll send a final 1.0 on destruction, iff lock=true
     */
    CurveUpdater(const Curve::Curve& curve,
                 Updater* updater,
                 bool lock = true)
     : curve(curve.clone()), updater(updater), term(!lock)
    {
      ;
    }

    ~CurveUpdater()
    {
      if (! term) {
        updater->set(1.0);
      }

      delete curve;
      delete updater;
    }

    CurveUpdater* clone() const override
    {
      return new CurveUpdater(*curve, updater->clone());
    }

    void set(Float progress) override
    {
      Float adj = (*curve)(progress);
      updater->set(adj);

      if (adj >= 1.0) {
        term = true;
      }
    }

    virtual void activate() override
    {
      updater->activate();
    }

  private:
    Curve::Curve* curve   = nullptr;
    Updater*      updater = nullptr;
    bool          term    = false;
  };

  
  /* Has a collection of sub-updaters which are all passed the same value
   * to `set'. */
  class ConcurrentUpdater: public Updater
  {
  public:
    ConcurrentUpdater()
      : Updater() {}

    ~ConcurrentUpdater()
    {
      for (auto& v: actions) {
        delete v;
      }
    }

    virtual ConcurrentUpdater* clone() const override
    {
      ConcurrentUpdater* r = new ConcurrentUpdater;
      for (auto& v: actions) {
        r->add(v->clone());
      }
      return r;
    }

    void add(Updater* updater)
    {
      if (updater) {
        actions.push_back(updater);
      }
    }

    void set(Float progress) override
    {
      for (auto& v: actions) {
        v->set(progress);
      }
    }

    virtual void activate() override
    {
      for (auto& v: actions) {
        v->activate();
      }
    }

  private:
    std::vector<Updater*> actions;
  };

  
  /* PropertyUpdater takes a property, and sets it based on interpolating the 
   * `begin' and `end' values along the value passed to `set'.
   */
  template<typename T>
  class PropertyUpdater: public Updater
  {
  public:
    typedef typename Property<T>::PropertyType PropertyType;

    PropertyUpdater(const Property<T>* property,
                    PropertyType end)
     : property(property), begin(property->get()), end(end)
    {
      D.assert_heap(property);
    }

    ~PropertyUpdater()
    {
      delete property;
    }

    PropertyUpdater<T>* clone() const override
    {
      return new PropertyUpdater<T>(property->clone(), end);
    }

    void set(Float progress) override
    {
      if (! activated) {
        activate();
      }
      
      property->set(interpolate(begin, end, progress));
    }

    virtual void activate()
    {
      this->begin = property->get();
      this->activated = true;
    }

  private:
    const Property<T>* property = nullptr;
    PropertyType       begin;
    PropertyType       end;
    bool               activated = false;
  };

  template<typename T>
  PropertyUpdater<T>* updater(const Property<T>* property,
                              typename Property<T>::PropertyType end)
  {
    return new PropertyUpdater<T>(property, end);
  }

}

/* As of now, the implementation does not require a macro, but for consistency 
 * with ps_property/ps_property_updater, we define it anyway. */
#define ps_updater(...) ::Ps::updater(__VA_ARGS__)

#define ps_property_updater(obj, prop, dest) \
  ps_updater(ps_property(obj, prop).clone(), dest)

#endif
