#ifndef PS_SFX_CLIP_HH
#define PS_SFX_CLIP_HH

#include <string>
#include "buffer.hh"
namespace Ps {
  namespace Sfx {

    class Source;

    class Clip: public Buffer
    {
    public:
      Clip(const std::string& file, bool upload = true,
                                    bool keep = false);
      Clip(const Clip&);
      ~Clip();

      Clip*        clone() const;
      size_t       channels() const;
      size_t       sample_rate() const;
      size_t       sample_size() const;
      size_t       sample_count() const;
      bool         play_via(Source* source);
      bool         update(Source* source);

      void         upload(bool keep_local = false) const;
      bool         uploaded() const;

      void         borrow_buffer(const Clip* b);
      int          buffer_id() const;

      const char*  pcm_data() const;
      size_t       pcm_data_size() const;

    private:
      struct Impl;
      Impl*  impl;
    };

  }
}

#endif
