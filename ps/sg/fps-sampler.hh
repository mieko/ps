#ifndef PS_SG_FPS_SAMPLER_HH
#define PS_SG_FPS_SAMPLER_HH

#include <cstddef>
#include <vector>

namespace Ps {
  namespace Sg {

    class FpsSampler
    {
    public:
      FpsSampler(size_t n_samples = 60);

      void    add_sample(Float frame_time);
      Float   fps() const;
      Float   time_per_frame() const;

    private:
      size_t             index;
      size_t             n_samples;
      std::vector<Float> samples;
    };

  }
}

#endif

