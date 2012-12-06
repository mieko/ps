#include "clip.hh"
#include "source.hh"
#include "al.hh"
#include "system.hh"

#include <cstdio>
#include <stdexcept>
#include <iterator>
#include <algorithm>
#include <vector>
#include <cassert>

#define OV_EXCLUDE_STATIC_CALLBACKS
#include <vorbis/codec.h>
#include <vorbis/vorbisfile.h>

namespace Ps {
  namespace Sfx {

    /* Impl is shared and refcounted */
    struct Clip::Impl
    {
      Impl() { ; }
      ~Impl();
      
      void  add_ref();
      void  release_ref();
      void  load_file(const std::string& s);

    public:
      size_t            ref_ct        = 1;
      std::vector<char> buffer;
      size_t            channels      = 0;
      size_t            sample_rate   = 0;
      size_t            sample_count  = 0;
      size_t            sample_size   = 0;
      ALuint            buffer_name   = 0;

    };

    Clip::Impl::~Impl()
    {
      assert(ref_ct == 0);
      if (buffer_name)
        alDeleteBuffers(1, &buffer_name);
    }

    void Clip::Impl::add_ref()
    {
      assert(ref_ct > 0);
      ++ref_ct;
    }

    void Clip::Impl::release_ref()
    {
      assert(ref_ct >= 1);
      if (--ref_ct == 0) {
        delete this;
      }
    }

    void Clip::Impl::load_file(const std::string& s)
    {
      assert(buffer.empty() && channels == 0);

      FILE* file = fopen(s.c_str(), "r");
      if (! file)
        throw std::runtime_error("couldnt open file: " + s);

      OggVorbis_File vf;
      int vret = ov_open(file, &vf, NULL, 0);
      if (vret < 0) {
        fclose(file);
        throw std::runtime_error("vorbis data not found: " + s);
      }

      const vorbis_info& info = *ov_info(&vf, -1);
      if (info.channels != 1 && info.channels != 2) {
        fclose(file);
        throw std::runtime_error("only 1 or 2 channels supported: " + s);
      }

      channels     = info.channels;
      sample_rate  = info.rate;
      sample_size  = 2;

      /* ov_pcm_total runs through the whole file */
      sample_count = ov_pcm_total(&vf, -1) / channels;

      buffer.resize(sample_count * channels * sample_size);
      size_t total_read = 0;

      for (;;) {
        int wtf = 0;
        long got = ov_read(&vf,
                           &buffer[total_read],
                           buffer.size() - total_read,

                           0, 2, 1,

                           &wtf);

        if (got == 0) {
          break;
        } else if (got > 0) {
          total_read += got;
        } else {
          ov_clear(&vf);
          throw std::runtime_error("weird result from vorbis stream: " + s);
        }
      }

      assert(total_read == buffer.size());
      ov_clear(&vf);
    }

    Clip::Clip(const std::string& filename, bool uploadc, bool keep)
     : impl(new Impl)
    {
      assert(System::instance());
      impl->load_file(filename);

      if (uploadc) {
        upload(keep);
      }
    }

    Clip::Clip(const Clip& rhs)
     : impl(rhs.impl)
    {
      impl->add_ref();
    }

    Clip::~Clip()
    {
      impl->release_ref();
    }

    Clip* Clip::clone() const
    {
      return new Clip(*this);
    }

    size_t Clip::channels() const
    {
      return impl->channels;
    }

    size_t Clip::sample_rate() const
    {
      return impl->sample_rate;
    }

    size_t Clip::sample_size() const
    {
      /* tremor outs host endian signed 16 bit pcm */
      return impl->sample_size;
    }

    size_t Clip::sample_count() const
    {
      return impl->sample_count;
    }

    const char* Clip::pcm_data() const
    {
      if (impl->buffer.empty())
        return 0;

      return &impl->buffer[0];
    }

    size_t Clip::pcm_data_size() const
    {
      return impl->buffer.size();
    }

    void Clip::upload(bool keep_local) const
    {
      alGetError();
      assert(alGetError() == 0);

      if (impl->buffer_name)
        return;

      alGenBuffers(1, &impl->buffer_name);
      assert(alGetError() == AL_NO_ERROR);

      ALenum format = 0;
      switch (channels())
      {
        case 1: format = AL_FORMAT_MONO16;   break;
        case 2: format = AL_FORMAT_STEREO16; break;
        default:
          D.warn("Weird clip: % channels; assuming 1", channels());
          format = AL_FORMAT_MONO16;
          break;
      }

      alBufferData(impl->buffer_name,
                   format,
                   &impl->buffer[0],
                   impl->buffer.size(),
                   impl->sample_rate);
      if (! keep_local)
        std::vector<char>().swap(impl->buffer);
    }

    bool Clip::uploaded() const
    {
      return impl->buffer_name != 0;
    }

    void Clip::borrow_buffer(const Clip* b)
    {
      assert(impl);
      if (b == this || b->impl == this->impl)
        return;
      impl->release_ref();
      b->impl->add_ref();
      this->impl = b->impl;
    }

    int Clip::buffer_id() const
    {
      return impl->buffer_name;
    }

    bool Clip::play_via(Source* src)
    {
      if (! src->has_voice())
        return false;

      alGetError();
      alSourcei(src->voice_id(), AL_LOOPING, src->loop());

      ALint current_buffer;
      alGetSourcei(src->voice_id(), AL_BUFFER, &current_buffer);
      if (buffer_id() != current_buffer) {
        alSourcei(src->voice_id(), AL_BUFFER, buffer_id());
      }
      alSourcePlay(src->voice_id());
      assert(alGetError() == 0);
      return false;
    }

    bool Clip::update(Source* src)
    {
      return src->playing();
    }

  }
}