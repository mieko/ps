#include "stream.hh"
#include "source.hh"
#include "system.hh"
#include "al.hh"

#include <stdexcept>
#include <cstdio>
#include <vector>
#include <cassert>

#define OV_EXCLUDE_STATIC_CALLBACKS
#include <vorbis/codec.h>
#include <vorbis/vorbisfile.h>

namespace Ps {
  namespace Sfx {

    struct Stream::Impl
    {
      Impl(Stream* inst, const std::string& filename, size_t buffer_size);
      ~Impl();

      void load_file(const std::string& s);

      bool update(ALuint source, bool loop);
      bool stream(ALuint buffer, bool loop);

    public:
      Stream*           inst            = nullptr;
      std::string       filename;
      FILE*             file            = nullptr;
      OggVorbis_File    vf;
      vorbis_info*      vinfo           = nullptr;
      vorbis_comment*   vcomment        = nullptr;

      std::vector<char> buffer;
      size_t            buffer_size     = 0;

      ALuint            buffer_names[2] = { 0 };
      ALenum            format          = 0;

    };

    Stream::Impl::Impl(Stream* inst,
                       const std::string& filename,
                       size_t buffer_size)
     : inst(inst),
       filename(filename),
       buffer_size(buffer_size)
    {
      assert(System::instance());
      buffer_names[0] = buffer_names[1] = 0;
      assert(buffer_size >= 4096);
      load_file(filename);
    }

    Stream::Impl::~Impl()
    {
      ;
    }

    void Stream::Impl::load_file(const std::string& s)
    {
      if (! (file = fopen(s.c_str(), "rb")))
        throw std::runtime_error("couldnt open stream: " + s);

      int r = ov_open(file, &vf, NULL, 0);
      if (r < 0) {
        fclose(file);
        throw std::runtime_error("couldnt parse vorbis file: " + s);
      }

      vinfo    = ov_info(&vf,-1);
      vcomment = ov_comment(&vf, -1);

      switch (vinfo->channels) {
        case 1: format = AL_FORMAT_MONO16;   break;
        case 2: format = AL_FORMAT_STEREO16; break;
        default:
          throw std::runtime_error("mono/stereo vorbis required");
      }
      alGetError();
      alGenBuffers(2, buffer_names);
    }


    bool Stream::Impl::update(ALuint source, bool loop)
    {
      /* In the future, we'll make an effort to keep the sound sync'd
       * while revoked.  */
      if (source == 0)
        return false;

      alGetError();
      bool active = true;

      int processed;
      alGetSourcei(source, AL_BUFFERS_PROCESSED, &processed);
      if (processed == 0)
        return true;

      while (processed--) {
        ALuint tmp;
        alSourceUnqueueBuffers(source, 1, &tmp);
        assert(tmp == buffer_names[0] || tmp == buffer_names[1]);
        active = stream(tmp, loop);
        alSourceQueueBuffers(source, 1, &tmp);
      }

      assert(alGetError() == 0);
      return active;
    }

    bool Stream::Impl::stream(ALuint buffer_name, bool loop)
    {
      if (buffer.empty())
        buffer.resize(buffer_size);

      size_t total_read = 0;
      for (;;) {
        int wtf;
        long result = ov_read(&vf,
                              &buffer[total_read],
                              buffer.size() - total_read,
                              0,
                              2,
                              1,
                              &wtf);
        if (result > 0)
          total_read += result;
        else if (result < 0)
          throw std::runtime_error("error reading ogg stream");
        else if (result == 0)
          break;
      }

      if (total_read == 0) {
        if (loop) {
          ov_raw_seek(&vf, 0);
          return stream(buffer_name, loop);
        } else {
          return false;
        }
      }

      alBufferData(buffer_name, format, &buffer[0],
                   total_read, vinfo->rate);
      return true;
    }

    Stream::Stream(const std::string& filename, size_t buffer_size)
     : impl(new Impl(this, filename, buffer_size))
    {
      ;
    }

    Stream::Stream(const Stream& rhs)
     : impl(new Impl(this, rhs.impl->filename, rhs.impl->buffer_size))
    {
      ;
    }

    Stream::Stream(const Stream* rhs)
     : impl(new Impl(this, rhs->impl->filename, rhs->impl->buffer_size))
    {
      ;
    }

    Stream::~Stream()
    {
      ov_clear(&impl->vf);
      alDeleteBuffers(2, impl->buffer_names);
      delete impl;
    }

    Stream* Stream::clone() const
    {
      return new Stream(*this);
    }

    size_t Stream::channels() const
    {
      return impl->vinfo->channels;
    }

    size_t Stream::sample_rate() const
    {
      return impl->vinfo->rate;
    }

    size_t Stream::sample_size() const
    {
      return 2;
    }

    bool Stream::play_via(Source* src)
    {
      if (! src->has_voice())
        return false;

      size_t loaded_ct = 0;
      alGetError();

      if (impl->stream(impl->buffer_names[0], src->loop())) {
        loaded_ct++;
      }

      if (loaded_ct > 0 && impl->stream(impl->buffer_names[1], src->loop())) {
        loaded_ct++;
      }

      if (loaded_ct != 0) {
        alSourceQueueBuffers(src->voice_id(), loaded_ct, impl->buffer_names);
        alSourcePlay(src->voice_id());
      }
      assert(alGetError() == 0);
      return loaded_ct > 0;
    }

    bool Stream::update(Source* src)
    {
      return impl->update(src->voice_id(), src->loop());
    }
  }
}