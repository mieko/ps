#include "display.hh"

namespace Ps {
  namespace Backend {

    Display::Display()
    {
      ;
    }

    Display::~Display()
    {
      ;
    }

    void Display::set_resize_callback(resize_callback* cb)
    {
      this->resize_cb = cb;
    }

    Display::resize_callback* Display::get_resize_callback()
    {
      return this->resize_cb;
    }

  }
}