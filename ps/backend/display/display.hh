#ifndef PS_BACKEND_DISPLAY_HH
#define PS_BACKEND_DISPLAY_HH

#include <string>
#include <stdexcept>

/* The Display is the main driver of the application.  A Display should create a
 * window in its constructor, but all it to be configured afterward.  The Window
 * should contain an OpenGL context, and be made current.
 *
 * The only thing this base class takes care of is setting the resize_callback,'
 * you should call this when the window is resized.
 *
 * `main; should loop indefinately.  The application will call "shutdown"
 * when its time to end.  Do not exit if the display has detected, e.g., a window
 * being closed.  post_quit on application like any other object.
 *
 * Time should be an increasing floating point value in seconds.
 *
 */

namespace Ps {
  namespace Backend {

    class Display
    {
    public:
      class Error: public ::std::runtime_error
      {
      public:
        Error(const std::string& s)
        : ::std::runtime_error(s) {}
      };

    public:
      Display();
      virtual ~Display();

    public:
      virtual std::string  name() const = 0;

      virtual void         shutdown() = 0;

      virtual void         swap_buffers() = 0;
      virtual Float        refresh_rate() const = 0;

      virtual void         set_caption(const std::string&) = 0;

      typedef void         (resize_callback)(int w, int h);
      virtual void         set_resize_callback(resize_callback*);
      virtual resize_callback*
                           get_resize_callback();

      virtual void         set_window_size(int w, int h) = 0;
      virtual void         window_size(int* x, int* y) const = 0;

      virtual bool         visible() const = 0;

      virtual Float        time() const = 0;

      virtual void         main() = 0;

    protected:
      resize_callback* resize_cb = nullptr;

    private:
      Display(const Display&) = delete;
      Display& operator=(const Display&) = delete;
    };

  }
}

#endif
