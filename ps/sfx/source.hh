#ifndef PS_SFX_SOURCE_HH
#define PS_SFX_SOURCE_HH

#include <ps/core/event.hh>
#include <ps/geom/point.hh>

namespace Ps {
  namespace Sfx {

    class Buffer;

    class Source: public Ps::EventSource
    {
    public:
      Source(const Buffer& b);
      virtual ~Source();

      virtual Buffer&   buffer() const;

      virtual void      set_position(Point p);
      virtual Point     position() const;

      virtual void      set_depth(Float d);
      virtual Float     depth() const;

      virtual void      set_pitch_multiplier(Float f);
      virtual Float     pitch_multiplier() const;

      virtual void      set_gain(Float f);
      virtual Float     gain() const;

      virtual void      set_loop(bool loop);
      virtual bool      loop() const;

      virtual void      play();
      virtual bool      playing() const;

      virtual unsigned  voice_id() const;
      virtual bool      has_voice() const;
      virtual bool      update();

      virtual void      set_priority(size_t);
      virtual size_t    priority() const;

      virtual void      revoke();
      virtual void      grant(unsigned handle);

    private:
      Source(const Source&) = delete;
      Source& operator=(const Source&) = delete;

    private:
      struct Impl;
      Impl*  impl;
    };

  }
}

#endif
