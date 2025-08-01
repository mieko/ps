#include "source.hh"
#include "buffer.hh"
#include "clip.hh"
#include "al.hh"
#include "system.hh"
#include <cassert>

namespace Ps {
  namespace Sfx {
    struct Source::Impl
    {
      Impl(Source* inst)
        : inst(inst)
      {
        assert(System::instance());
      }

      void sync_voice();
      void set_buffer(const Buffer& b);

    public:
      Source*  inst             = nullptr;
      bool     loop             = false;
      ALuint   source_name      = 0;
      Buffer*  buffer           = nullptr;

      Vec2     position         = Vec2::zero();
      Float    depth            = 0.0f;
      Float    pitch_multiplier = 1.0f;
      Float    gain             = 1.0f;
      size_t   priority         = 50;
    };

    void Source::Impl::sync_voice()
    {
      if (inst->has_voice()) {
        alSource3f(source_name, AL_POSITION, position.x(), position.y(), depth);
        alSourcef(source_name, AL_GAIN, gain);
        alSourcef(source_name, AL_PITCH, pitch_multiplier);
      }
    }

    void Source::Impl::set_buffer(const Buffer& b)
    {
      delete buffer;
      buffer = b.clone();
    }

    Source::Source(const Buffer& b)
     : impl(new Impl(this))
    {
      impl->set_buffer(b);
    }

    Source::~Source()
    {
      if (has_voice()) {
        alSourceStop(impl->source_name);
        int nqueued;
        alGetSourcei(impl->source_name, AL_BUFFERS_QUEUED, &nqueued);

        while (nqueued) {
          ALuint tmp;
          alSourceUnqueueBuffers(impl->source_name, 1, &tmp);
          --nqueued;
        }
        alDeleteSources(1, &impl->source_name);
      }

      System::instance()->remove_source(this);
      delete impl->buffer;
      delete impl;
    }


    Buffer& Source::buffer() const
    {
      return *(impl->buffer);
    }

    void Source::set_position(Point p)
    {
      if (impl->position != p) {
        impl->position = p;
        impl->sync_voice();
      }
    }

    Point Source::position() const
    {
      return impl->position;
    }

    void Source::set_depth(Float d)
    {
      if (impl->depth != d) {
        impl->depth = d;
        impl->sync_voice();
      }
    }

    Float Source::depth() const
    {
      return impl->depth;
    }

    void Source::set_pitch_multiplier(Float f)
    {
      impl->pitch_multiplier = f;
    }

    Float Source::pitch_multiplier() const
    {
      return impl->pitch_multiplier;
    }

    void Source::set_loop(bool b)
    {
      impl->loop = b;
    }

    bool Source::loop() const
    {
      return impl->loop;
    }

    void Source::set_gain(Float f)
    {
      impl->gain = f;
      impl->sync_voice();
    }

    Float Source::gain() const
    {
      return impl->gain;
    }

    void Source::play()
    {
      assert(System::instance());

      if (! has_voice())
        System::instance()->request_voice(this);

      if (has_voice()) {
        bool has_more = impl->buffer->play_via(this);
        if (! has_more)
          System::instance()->release_voice(this);
      }
    }

    void Source::set_priority(size_t priority)
    {
      impl->priority = priority;
    }

    size_t Source::priority() const
    {
      return impl->priority;
    }

    bool Source::playing() const
    {
      if (! has_voice())
        return false;

      ALenum res;
      alGetSourcei(impl->source_name, AL_SOURCE_STATE, &res);
      return res == AL_PLAYING;
    }

    unsigned Source::voice_id() const
    {
      return impl->source_name;
    }

    bool Source::has_voice() const
    {
      return impl->source_name != 0;
    }

    bool Source::update()
    {
      /* buffer knows what to do if we're revoked */
      bool has_more = impl->buffer->update(this);
      if (has_voice() && !has_more)
        System::instance()->release_voice(this);
      return has_more;
    }

    void Source::revoke()
    {
      assert(has_voice());

      if (playing())
        alSourceStop(impl->source_name);
      impl->source_name = 0;
    }

    void Source::grant(unsigned handle)
    {
      assert(! has_voice());

      impl->source_name = handle;
      impl->sync_voice();
    }

  }
}
