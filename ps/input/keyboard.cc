#include "keyboard.hh"

#include <set>
#include <cstdint>
#include <cassert>

namespace Ps {
  struct Keyboard::Impl
  {
    Impl(Keyboard* inst)
     : inst(inst) {}

    void post_key_press_or_release(bool press, KeyCode c);

    static bool single_key(KeyCode c);

    Keyboard*          inst            = nullptr;
    KeyCode            modifiers_down  = 0;
    std::set<KeyCode>  down_keys;
  };


  void Keyboard::Impl::post_key_press_or_release(bool press, KeyCode c)
  {
    if ((c & ALL_MODIFIERS) != 0 && (c & ~ALL_MODIFIERS) != 0) {
      D.warn("KB driver posted modifier+code with one event.");
    }

    if (press) {
      #ifndef NDEBUG
      if (down_keys.find(c) != end(down_keys)) {
        D.warn("key pressed which was already marked `down'.");
      }
      #endif

      down_keys.insert(c);
      if (c & ALL_MODIFIERS) {
        modifiers_down |= (c & ALL_MODIFIERS);
      }
      inst->emit(KeyPressEvent(modifiers_down, c));

    } else {
      #ifndef NDEBUG
        if (down_keys.find(c) == end(down_keys)) {
          D.warn("key released which wasn't marked `down'.");
        }
      #endif


      down_keys.erase(c);
      if (c & ALL_MODIFIERS) {
        modifiers_down &= ~(c & ALL_MODIFIERS);
      }
      inst->emit(KeyReleaseEvent(modifiers_down, c));
    }
  }

  bool Keyboard::Impl::single_key(KeyCode c)
  {
    KeyCode mods = c & ALL_MODIFIERS;
    if (mods != 0) {
      /* if c contains a modifier, it should only be ONE modifier.  Which 
       * means only 1 bit should be set in the ALL_MODIFIERS mask.  If only
       * a single bit is set, that means it's a power of two.  Let's test for 
       * that.
       */
      if ((mods & (mods - 1))) {
          return false;
      }

      /* Also, if a modifier is present, we should have no other key in the
       * lower 8 bits.  We shouln't allow for LCTRL|'a' */
      if ((c & ~ALL_MODIFIERS) != 0) {
          return false;
      }
    }
    return true;
  }

  Keyboard::Keyboard()
   : impl(new Impl(this))
  {
    ;
  };

  Keyboard::~Keyboard()
  {
    delete impl;
  }

  Keyboard* Keyboard::instance()
  {
    static Keyboard* r = new Keyboard;
    return r;
  }

  Keyboard::KeyCode Keyboard::modifiers() const
  {
    return impl->modifiers_down;
  }

  bool Keyboard::is_modifier(KeyCode c) const
  {
    assert(Impl::single_key(c));
    return ((c & ALL_MODIFIERS) != 0) && ((c & ~ALL_MODIFIERS) == 0);
  }

  bool Keyboard::is_key_down(KeyCode c) const
  {
    assert(impl->single_key(c));
    return impl->down_keys.find(c) != end(impl->down_keys);
  }

  void Keyboard::post_key_press(KeyCode c)
  {
    assert(Impl::single_key(c));
    impl->post_key_press_or_release(true, c);
  }

  void Keyboard::post_key_release(KeyCode c)
  {
    assert(Impl::single_key(c));
    impl->post_key_press_or_release(false, c);
  }

}