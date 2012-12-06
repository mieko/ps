#ifndef PS_SFX_STREAM_HH
#define PS_SFX_STREAM_HH

#include "buffer.hh"

namespace Ps {
  namespace Sfx {

    class Stream: public Buffer
    {
    public:
      Stream(const std::string& filename,
             size_t buffer_size = PS_SFX_BUFFER_SIZE);
      Stream(const Stream* borrowed_buffer);

      virtual ~Stream();

      virtual Stream*   clone() const;
      virtual size_t    channels() const;
      virtual size_t    sample_rate() const;
      virtual size_t    sample_size() const;
      virtual bool      play_via(Source*);
      virtual bool      update(Source*);

    private:
      Stream(const Stream&);

      struct Impl;
      Impl*  impl;
    };

  }
}

#endif
