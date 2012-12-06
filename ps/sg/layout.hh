#ifndef PS_SG_LAYOUT_HH
#define PS_SG_LAYOUT_HH

namespace Ps {
  namespace Sg {

    class SizePolicy
    {
      
    };

    class Layout
    {
    public:
                Layout(Actor* container);
      virtual  ~Layout();

      virtual  void add(Actor* managed);
      virtual  void remove(Actor* a);
      virtual  bool has_actor(Actor* a) const;

      virtual  void layout();

    protected:
      std::vector<Actor*> actors;
    };

    class BoxLayout: public Layout
    {
    public:
    };

  }
}

#endif
