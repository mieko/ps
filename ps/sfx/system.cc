#include "system.hh"
#include "source.hh"
#include "al.hh"

#include <ps/core/clock.hh>
#include <ps/core/event.hh>

#include <algorithm>
#include <deque>
#include <set>
#include <cassert>

namespace Ps {
  namespace Sfx {

    struct System::Impl: public ::Ps::EventSink
    {
      Impl(System* inst)
       : inst(inst) {}

      void open_device();
      void init_scene();

      void on_tick(const Clock::TickEvent&);

    public:
      System*               inst        = nullptr;
      Float                 scale       = 1.0f;
      ALCdevice*            device      = nullptr;
      ALCcontext*           context     = nullptr;
      std::deque<Source*>   sources;
      std::set<Source*>     free_list;
    };

    void System::Impl::open_device()
    {
      alGetError();
      device = alcOpenDevice(NULL);
      if (! device) {
        throw DeviceError("could not open sound device");
      }
      context = alcCreateContext(device, NULL);
      alcMakeContextCurrent(context);
      assert(alGetError() == AL_NO_ERROR);
    }

    void System::Impl::init_scene()
    {
      alGetError();
    }

    void System::Impl::on_tick(const Clock::TickEvent&)
    {
      inst->update();
    }

    System* System::instance()
    {
      static System* r = new System();
      return r;
    }

    System::System(Float scale)
     : impl(new Impl(this))
    {
      Clock::instance()->connect(impl, &Impl::on_tick);

      impl->scale = scale;
      impl->open_device();
      impl->init_scene();
    }

    System::~System()
    {
      if (impl->device && impl->context) {
        alcMakeContextCurrent(0);
        alcDestroyContext(impl->context);
        alcCloseDevice(impl->device);
      }

      Clock::instance()->disconnect(impl, &Impl::on_tick);

      delete impl;
    }

    void System::add_source(Source* src)
    {
      assert(src);
      assert(std::find(begin(impl->sources), end(impl->sources), src)
                       == end(impl->sources));

      impl->sources.push_back(src);
    }

    void System::remove_source(Source* src)
    {
      impl->free_list.erase(src);
      std::deque<Source*>::iterator it = std::find(begin(impl->sources),
                                                   end(impl->sources),
                                                   src);
      if (it != end(impl->sources))
        impl->sources.erase(it);
    }

    bool System::update()
    {
      bool r = false;
      for (auto& it: impl->sources) {
        if (it->update()) {
          r = true;
        }
      }
      return r;
    }

    /* All sources are "virtual", in that they are not actually bound to
     * hardware unless they need to be.  request_voice normally just hands
     * them out, up until the hardware limit, then it gets tricky.  Sources
     * mark voices as unused when they're done with them via release_voice.
     *
     * When we're running short, we run through the voices which have been
     * marked unused, and take the one with the least priority.  If that doesnt
     * work, we revoke the voice of something with a lesser priority.
     *
     * And then there's always the chance we'll just not grant().
     */

    void System::request_voice(Source* src)
    {
      assert(src);

      std::set<Source*>::iterator free_it = impl->free_list.find(src);
      if (free_it != end(impl->free_list))
        impl->free_list.erase(free_it);

      if (src->has_voice())
        return;

      /* First let's see if we can just hand one out... */
      ALuint voice = 0;
      alGetError();
      alGenSources(1, &voice);
      if (alGetError() == 0) {
        src->grant(voice);
        assert(src->has_voice());
        return;
      }

      /* Items in the free list have freely given up their voice, so items of 
       * the same priority can be revoked. */
      Source* unlucky = src;
      for (auto& it: impl->free_list) {
        assert(it->has_voice());
        assert(it != src);

        if (it->priority() >= unlucky->priority()) {
          unlucky = it;
        }
      }

      /* we got one */
      if (unlucky != src) {
        voice = unlucky->voice_id();
        unlucky->revoke();
        assert(! unlucky->has_voice());
        impl->free_list.erase(unlucky);
        src->grant(voice);
        assert(src->has_voice());
      }

      /* Fuck, find the highest priority and revoke it */
      for (auto& it: impl->sources) {
        if (it->has_voice() && it->priority() > unlucky->priority()) {
          unlucky = it;
        }
      }

      /* sorry guy, no grant() for you */
      if (unlucky == src) {
        return;
      } else {
        voice = unlucky->voice_id();
        unlucky->revoke();
        assert(! unlucky->has_voice());
        src->grant(voice);
        assert(src->has_voice());
      }
    }

    void System::release_voice(Source* src)
    {
      if (! src->has_voice())
        return;
      impl->free_list.insert(src);
    }

  }
}