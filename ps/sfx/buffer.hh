#ifndef PS_SFX_BUFFER_HH
#define PS_SFX_BUFFER_HH

namespace Ps {
  namespace Sfx {
    class Source;

    class Buffer: public EventSource
    {
    public:
      virtual ~Buffer() {};
      virtual Buffer*   clone() const = 0;
      virtual size_t    channels() const = 0;
      virtual size_t    sample_rate() const = 0;
      virtual size_t    sample_size() const = 0;

      virtual bool      play_via(Source* src) = 0;
      virtual bool      update(Source* src) = 0;
    };

  }
}

#endif
