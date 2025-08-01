#include "fps-sampler.hh"

#include <numeric>

namespace Ps {
  namespace Sg {

    FpsSampler::FpsSampler(size_t n_samples)
     : index(0), n_samples(n_samples)
    {
      samples.reserve(n_samples);
    }

    void FpsSampler::add_sample(Float frame_time)
    {
      if (index < samples.size()) {
        samples[index] = frame_time;
      } else {
        samples.push_back(frame_time);
      }

      if (++index == n_samples)
        index = 0;
    }

    Float FpsSampler::fps() const
    {
      return 1.0f / time_per_frame();
    }

    Float FpsSampler::time_per_frame() const
    {
      if (samples.empty())
        return 1.0f;

      return std::accumulate(begin(samples),
                             end(samples), 0.0f) / samples.size();
    }

  }
}