#ifndef PS_ANIM_ACTION_HH
#define PS_ANIM_ACTION_HH

/*
 * An action is an object which has a `set' method which accepts time.  Every
 * action should have {an,a list of} either sub-actions it is modifying, or 
 * an updater, which gets its progress scaled appropriately based on the time 
 * duration
 */

#include "updater.hh"

namespace Ps {
  /* Currently, this is not actually queried by the system, but in the future,
   * we may want more dynamic information for serialization, etc.
   */
  
  #define ps_action(T, P)                                               \
    static const std::string& static_action_name()                      \
    {                                                                   \
      static const std::string r( P::static_action_name() + " < " #T ); \
      return r;                                                         \
    }                                                                   \
    virtual const std::string& action_name() const                      \
    {                                                                   \
      return static_action_name();                                      \
    }

  
  class Action
  {
  public:
    ps_event(ActionEvent);

    Action() {}

    static const std::string& static_action_name()
    {
      static const std::string r("Ps::Action");
      return r;
    }

    virtual const std::string& action_name() const
    {
      return static_action_name();
    }
    
    virtual ~Action() {}
    virtual Action* clone() const = 0;

    virtual void set(Float time) = 0;
    virtual void activate() {};

    virtual Float duration() const = 0;

    virtual bool finite() const
    {
      return duration() != std::numeric_limits<Float>::infinity();
    }

  private:
    Action(const Action&);
    Action& operator=(const Action&);
  };


  /* IndeterminiteTimeAction acts to the outside world as if its duration was 
   * infinity.  It terminates itself by emitting CompleteEvent
   */
  class IndeterminteTimeAction: public Action,
                                public ::Ps::EventSource
  {
  public:
    ps_action(IndeterminteTimeAction, Action);
    ps_event(CompleteEvent, ActionEvent);

    IndeterminteTimeAction* clone() const override = 0;

    Float duration() const override
    {
      return std::numeric_limits<Float>::infinity();
    }
  };

  
  /* The most common: knows its entire duration at creation time. */
  class FiniteTimeAction: public Action
  {
  public:
    ps_action(FiniteTimeAction, Action);

    FiniteTimeAction(Float duration)
      : m_duration(duration)
    {
      ;
    }

    FiniteTimeAction* clone() const override = 0;

    Float duration() const override
    {
      return m_duration;
    }

  protected:
    void set_duration(float duration)
    {
      m_duration = duration;
    }

  private:
    Float m_duration;
  };

  
  /* A FiniteTimeAction with a duration of 0 */
  class InstantAction: public FiniteTimeAction
  {
  public:
    ps_action(InstantAction, FiniteTimeAction);

    InstantAction()
     : FiniteTimeAction(0.0)
    {
      ;
    }
    
    InstantAction* clone() const override = 0;
  };


  /* When triggerred, it emits the arguments given in its constructor, which
   * are forwarded directly to EventSource::connect.  It emits ActionEvent
   */
  class EmitAction: public InstantAction,
                    public EventSource
  {
  public:
    ps_event(EmitActionEvent);

  public:
    ps_action(EmitAction, InstantAction);

    EmitAction()
     : InstantAction() {}

    template<typename ...Rest>
    EmitAction(Rest... args)
     : InstantAction()
    {
      connect(args...);
    }

    EmitAction* clone() const override
    {
      EmitAction* r = new EmitAction();
      r->copy_connections_from(this);
      return r;
    }

    void set(Float time) override
    {
      D.log("EMITTING this=%", this);
      emit(EmitActionEvent());
    }
  };

  
  /* Does nothing, for a fixed amount of time. */
  class DelayAction: public FiniteTimeAction
  {
  public:
    ps_action(DelayAction, FiniteTimeAction);

    DelayAction(Float duration)
     : FiniteTimeAction(duration) {}

    DelayAction* clone() const override
    {
      return new DelayAction(duration());
    }

    virtual void set(Float time) override
    {
      ;
    }
  };


  /* An Action created by binding a time to an Updater. */
  class UpdateAction: public FiniteTimeAction
  {
  public:
    ps_action(UpdateAction, FiniteTimeAction);

    UpdateAction(Float duration, Updater* updater)
     : FiniteTimeAction(duration), updater(updater)
    {
      ;
    }

    ~UpdateAction()
    {
      delete updater;
    }

    UpdateAction* clone() const override
    {
      return new UpdateAction(duration(), updater->clone());
    }

    void set(Float time) override
    {
      Float adj = time / duration();
      adj = adj < 0.0 ? 0.0 : (adj > 1.0 ? 1.0 : adj);

      updater->set(adj);
    }

    void activate() override
    {
      updater->activate();
    }

  private:
    Updater* updater = nullptr;
  };

  /* A list of actions which run concurrently.  The duration is the longest 
   * sub-action's duration.
   */
  class ConcurrentAction: public FiniteTimeAction
  {
  public:
    ps_action(ConcurrentAction, FiniteTimeAction);

    ConcurrentAction()
     : FiniteTimeAction(0.0)
    {

    }

    template<typename ...Rest>
    ConcurrentAction(Rest... args)
     : FiniteTimeAction(0.0)
    {
      Action* a[] = {args...};
      for (size_t i = 0; i != sizeof...(args); ++i) {
        add(a[i]);
      }
    }

    ~ConcurrentAction()
    {
      for (auto& v: actions) {
        delete v;
      }
    }

    virtual ConcurrentAction* clone() const override
    {
      ConcurrentAction* r = new ConcurrentAction;
      copy_actions_to(r);
      return r;
    }

    void add(Action* ac)
    {
      if (ac == nullptr) {
        return;
      }

      Float t = ac->duration();
      if (t > duration()) {
        set_duration(t);
      }
      actions.push_back(ac);

    }

    void activate() override
    {
      for (auto& v: actions) {
        v->activate();
      }
    }

    void set(Float t) override
    {
      for (auto& v: actions) {
        if (t <= v->duration()) {
          v->set(t);
        }
      }
    }

  protected:
    void copy_actions_to(ConcurrentAction* dest) const
    {
      for (auto& v: actions) {
        dest->add(v->clone());
      }
    }

  private:
    std::vector<Action*> actions;
  };


  /* A list of actions that occur in sequence.   Care is taken to set() all the
   * sub-actions when set() is called in such a way that would skip them.
   */
  class SequenceAction: public FiniteTimeAction
  {
  public:
    ps_action(SequenceAction, FiniteTimeAction);

    SequenceAction()
      : FiniteTimeAction(0.0), current(0), last_time(-1), last_activate(0) {}

    template<typename ...Rest>
    SequenceAction(Rest... args)
     : FiniteTimeAction(0.0), current(0), last_time(-1), last_activate(0)
    {
      FiniteTimeAction* a[] = {args...};
      for (size_t i = 0; i != sizeof...(args); ++i) {
        add(a[i]);
      }
    }

    SequenceAction* clone() const override
    {
      SequenceAction* r = new SequenceAction();
      copy_actions_to(r);
      return r;
    }

    ~SequenceAction()
    {
      for (auto& v: actions) {
        delete v.second;
      }
    }

    void add(FiniteTimeAction* ac)
    {
      if (ac == nullptr)
        return;

      actions.push_back(std::make_pair(duration(), ac));
      set_duration(duration() + ac->duration());
    }

    virtual void set(Float time) override;

    void activate() override
    {
      for (auto& v: actions) {
        v.second->activate();
      }
    }

  protected:
    void set_with_activate(FiniteTimeAction* ac, Float t);
    void copy_actions_to(SequenceAction* dst) const
    {
      for (auto& v: actions) {
        dst->add(v.second->clone());
      }
    }

  private:
    std::vector< std::pair<Float, FiniteTimeAction*> > actions;
    size_t                         current       = 0;
    Float                          last_time     = 0.0f;
    FiniteTimeAction*              last_activate = nullptr;
  };

  /* Modifies an action to run it in reverse. */
  class ReverseAction: public FiniteTimeAction
  {
  public:
    ps_action(ReverseAction, FiniteTimeAction);

    ReverseAction(FiniteTimeAction* action)
     : FiniteTimeAction(action->duration()), action(action)
    {
      ;
    }

    ~ReverseAction()
    {
      delete action;
    }

    ReverseAction* clone() const override
    {
      return new ReverseAction(action->clone());
    }

    void set(Float time) override
    {
      action->set(duration() - time);
    }

    void activate() override
    {
      action->activate();
    }

  private:
    FiniteTimeAction* action = nullptr;
  };


  /* Repeats a sub-action N times. */
  class RepeatNAction: public FiniteTimeAction
  {
  public:
    ps_action(RepeatNAction, FiniteTimeAction);

    RepeatNAction(Float times, FiniteTimeAction* action)
     : FiniteTimeAction(action->duration() * times), action(action),
       times(times), instant_times(0)
    {
      if (action->duration() == 0.0f) {
        instant_times = (size_t) times;
      }
    }

    RepeatNAction* clone() const override
    {
      return new RepeatNAction(times, action->clone());
    }

    void set(Float time) override
    {
      if (time > duration())
        return;
      
      /* handles InstantActions, and avoids divide-by-zero */
      if (instant_times != 0) {
        for (size_t i = 0; i != instant_times; ++i) {
          action->set(0);
        }
      } else {
        action->set(fmod(time, action->duration()));
      }
    }

    ~RepeatNAction()
    {
      delete action;
    }

    void activate() override
    {
      action->activate();
    }
    
  private:
    FiniteTimeAction* action        = nullptr;
    Float             times         = 0.0f;
    size_t            instant_times = 0;
  };


  /* An action that does not have a fixed duration */
  class InfiniteTimeAction: public Action
  {
  public:
    ps_action(InfiniteTimeAction, Action);

    Float duration() const override
    {
      return std::numeric_limits<Float>::infinity();
    }

    InfiniteTimeAction* clone() const override = 0;

  };


  /* Repeats a sub-action indefinitely. */
  class RepeatForeverAction: public InfiniteTimeAction
  {
  public:
    ps_action(RepeatForeverAction, InfiniteTimeAction);

    RepeatForeverAction(FiniteTimeAction* action)
     : action(action)
    {
      ;
    }

    ~RepeatForeverAction()
    {
      delete action;
    }

    RepeatForeverAction* clone() const override
    {
      return new RepeatForeverAction(action->clone());
    }

    void set(Float time) override
    {
      Float d = action->duration();
      action->set(d == 0.0 ? 0.0 : std::fmod(time, d));
    }

  private:
    FiniteTimeAction* action = nullptr;
  };

}

#endif
