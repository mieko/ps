#ifdef PS_DISPLAY_GLFW

#include "glfw-display.hh"

#include <GL/glew.h>
#include <GL/glfw.h>

#include <cassert>

#include <ps/input/keyboard.hh>
#include <ps/input/mouse.hh>
#include <ps/backend/gl.hh>
#include <ps/core/main-loop.hh>
#include <ps/core/application.hh>


namespace Ps {
  namespace Backend {

    namespace {
      static Keyboard::KeyCode keyboard_translate(int k)
      {
        if ((k >= 'a' && k <= 'z') || (k >= 'A' && k <= 'Z'))
          return static_cast<Keyboard::KeyCode>(tolower(k));

        switch (k) {
          case GLFW_KEY_LCTRL:  return Keyboard::LCTRL;
          case GLFW_KEY_RCTRL:  return Keyboard::RCTRL;
          case GLFW_KEY_LSHIFT: return Keyboard::LSHIFT;
          case GLFW_KEY_RSHIFT: return Keyboard::RSHIFT;
          case GLFW_KEY_LSUPER: return Keyboard::COMMAND;
          case GLFW_KEY_RSUPER: return Keyboard::COMMAND;
          case GLFW_KEY_LALT:   return Keyboard::LALT;
          case GLFW_KEY_RALT:   return Keyboard::RALT;
          case GLFW_KEY_ESC:    return Keyboard::ESC;
          case GLFW_KEY_ENTER:  return Keyboard::ENTER;
          case GLFW_KEY_SPACE:  return Keyboard::SPACE;
        }
        return 0;
      }
    }

    struct GlfwDisplay::Impl
    {
      Impl(GlfwDisplay* inst)
        : inst(inst)
      {
        global_inst = inst;
      }

      ~Impl()
      {
        assert(inst != nullptr);
      }

      static void GLFWCALL resize_wrapper(int w, int h);

      static void GLFWCALL key_wrapper(int key, int state);

      static void GLFWCALL mouse_motion_wrapper(int x, int y);
      static void GLFWCALL mouse_button_wrapper(int b, int state);
      static void GLFWCALL mouse_wheel_wrapper(int wheeld);
      static int  GLFWCALL window_close_wrapper();

      GlfwDisplay*           inst      = nullptr;
      int                    wheel_pos = 0;

      static GlfwDisplay*    global_inst;      
    };

    GlfwDisplay* GlfwDisplay::Impl::global_inst(nullptr);


    void GlfwDisplay::Impl::resize_wrapper(int w, int h)
    {
      if (global_inst->resize_cb)
        global_inst->resize_cb(w, h);
    }


    void GlfwDisplay::Impl::key_wrapper(int key, int state)
    {
      if (state == GLFW_PRESS) {
        Keyboard::instance()->post_key_press(keyboard_translate(key));
      } else if (state == GLFW_RELEASE) {
        Keyboard::instance()->post_key_release(keyboard_translate(key));
      }
    }

    void GlfwDisplay::Impl::mouse_button_wrapper(int button, int state)
    {
      if (state == GLFW_PRESS) {
        Mouse::instance()->post_press(button+1);
      } else {
        Mouse::instance()->post_release(button+1);
      }
    }

    void GlfwDisplay::Impl::mouse_motion_wrapper(int x, int y)
    {
      Mouse::instance()->post_motion(x, y);
    }

    void GlfwDisplay::Impl::mouse_wheel_wrapper(int wheel_abs)
    {
      int wheel_delta = global_inst->impl->wheel_pos - wheel_abs;
      global_inst->impl->wheel_pos = wheel_abs;

      if (wheel_delta != 0)
        Mouse::instance()->post_scroll(wheel_delta);
    }

    int GlfwDisplay::Impl::window_close_wrapper()
    {
      ::Ps::Application::instance()->post_quit();
      return GL_TRUE;
    }

    GlfwDisplay::GlfwDisplay()
      : Display(), impl(new Impl(this))
    {
      /* We cannot initialize the rest until we have a context. */
      if (! glfwInit())
        throw Error("glfw initialization failed");

      static bool opened = false;
      if (opened)
        return;
      opened = true;
      int win_st = glfwOpenWindow(320, 480, 8, 8, 8, 8,
                                  24, 1, GLFW_WINDOW);
      if (win_st != GL_TRUE) {
        glfwTerminate();
        throw Error("glfw context creation failed.");
      }

      glfwSwapInterval(true);
      glfwEnable(GLFW_STICKY_KEYS);
      glfwSetWindowTitle("Ps");

      GLenum glew_status = glewInit();
      if (glew_status != GLEW_OK) {
        throw Error("glew initialization failed: " +
                    std::string((const char*)
                                glewGetErrorString(glew_status)));
      }


      glfwSetWindowSizeCallback(impl->resize_wrapper);

      glfwSetKeyCallback(impl->key_wrapper);

      glfwSetMousePosCallback(impl->mouse_motion_wrapper);
      glfwSetMouseWheelCallback(impl->mouse_wheel_wrapper);
      glfwSetMouseButtonCallback(impl->mouse_button_wrapper);
      glfwSetWindowCloseCallback(impl->window_close_wrapper);
    }

    GlfwDisplay::~GlfwDisplay()
    {
      delete impl;
    }

    std::string GlfwDisplay::name() const
    {
      return "GlfwDisplay";
    }


    void GlfwDisplay::shutdown()
    {
      glfwCloseWindow();
      glfwTerminate();
    }

    void GlfwDisplay::swap_buffers()
    {
      glfwSwapBuffers();
    }


    Float GlfwDisplay::refresh_rate() const
    {
      return glfwGetWindowParam(GLFW_REFRESH_RATE);
    }

    void GlfwDisplay::set_caption(const std::string& caption)
    {
      glfwSetWindowTitle(caption.c_str());
    }

    void GlfwDisplay::set_window_size(int w, int h)
    {
      glfwSetWindowSize(w, h);
    }

    void GlfwDisplay::window_size(int* x, int* y) const
    {
      glfwGetWindowSize(x, y);
    }

    bool GlfwDisplay::visible() const
    {
      return !glfwGetWindowParam(GLFW_ICONIFIED);
    }

    Float GlfwDisplay::time() const
    {
      return glfwGetTime();
    }

    void GlfwDisplay::main()
    {
      while (! Application::instance()->quit_requested()) {
        ::Ps::MainLoop::instance()->post_iteration(time());
      }
    }

  }
}

#endif
