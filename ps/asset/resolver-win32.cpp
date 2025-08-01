#include "resolver.hh"

#include <algorithm>
#include <functional>
#include <cstdio>
#include <cassert>

#if !defined(_WIN32)
#  error "This is the win32 implementation"
#endif

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace Ps {
  namespace Asset {

    struct Resolver::Impl
    {
      std::string base;

      Impl(Resolver*) {}
      void  initialize(const std::string&, const std::string& s = "");
    };

    /* note: this will initialize from a directory OR a file:
     * the file is converted to its containing directory. */
    void Resolver::Impl::initialize(const std::string& basei,
                                    const std::string& offset)
    {
      std::string base = basei.empty() ? "." : basei;
      struct stat sb;

      if (stat(base.c_str(), &sb) == 0) {
        /* if we've got a regular file, recurse on the dirname */
        if (S_ISREG(sb.st_mode)) {
          char buf[FILENAME_MAX] = {0};
          std::copy(base.begin(), base.end(), buf);

          if (dirname(buf)) {
            struct stat testd;
            if (stat(buf, &testd) == 0 && S_ISDIR(testd.st_mode)) {
              initialize(std::string(buf), offset);
              return;
            }
          }
        }

        /* apply offset after file->dir, recurse with empty offset */
        if (! offset.empty()) {
          initialize(base + "/" + offset, "");
          return;
        }

        /* if this fails, we're in trouble */
        if (S_ISDIR(sb.st_mode)) {
          this->base = base;
          return;
        }
      }

      throw NotFoundError("not a directory: " + base);
    }


    /* Determine data dir based on argv0 */
    Resolver::Resolver()
     : impl(0)
    {
      Resolver tmp = from_bin();
      this->impl = tmp.impl;
      tmp.impl = 0;
    }

    Resolver::Resolver(const Resolver& r, const std::string& offset)
     : impl(new Impl(this))
    {
      impl->initialize(r.base(), offset);
    }

    Resolver::Resolver(const std::string& base,
                       const std::string& offset)
     : impl(new Impl(this))
    {
      impl->initialize(base, offset);
    }

    Resolver::Resolver(const Resolver& rhs)
     : impl(new Impl(*rhs.impl))
    {
      ;
    }

    Resolver* Resolver::clone() const
    {
      return new Resolver(*this);
    }

    Resolver::~Resolver()
    {
      delete impl;
    }

    Resolver Resolver::from_env(const std::string& env_key,
                                const std::string& offset)
    {
      /* If the env var was set, the env var points to an actual name,
       * and that name is a directory.  Use it. */
      if (! env_key.empty()) {
        struct stat sb;
        const char* env_val = getenv(env_key.c_str());
        if (env_val && *env_val && (stat(env_val, &sb) == 0)) {
          return Resolver(env_val, offset);
        }
      }

      std::string msg = "couldnt file data dir: try setting `" + env_key + "'";
      throw NotFoundError(msg.c_str());
    }

    Resolver Resolver::from_bin(const std::string& offset)
    {
      char buf[PATH_MAX];
      if (DWORD len = GetModuleFileNameA(0, buf, sizeof(buf))) {
        return Resolver(std::string(buf, len), offset);
      }

      throw Error("unable to determine application location");
    }

    Resolver Resolver::from_env_bin(const std::string& env_key,
                                    const std::string& offset)
    {
      try {
        return Resolver::from_env(env_key, offset);
      } catch (const Error&) {
        ;
      }

      return Resolver::from_bin(offset);
    }

    std::string Resolver::base() const
    {
      return impl->base;
    }

    void Resolver::set_base(const std::string& s, bool test)
    {
      if (test) {
        impl->initialize(s);
      } else {
        impl->base = s;
      }
    }

    std::string Resolver::get(const std::string& asset_name,
                              unsigned find_flags) const
    {
      /* not both */
      assert(((find_flags & REQUIRE_FILE) | (find_flags & REQUIRE_DIR))
              != (REQUIRE_FILE | REQUIRE_DIR));

      std::string asset = impl->base + "/" + asset_name;

      if (find_flags == 0)
        return asset;

      struct stat st;
      if (stat(asset.c_str(), &st) != 0) {
        throw NotFoundError(asset_name + " doesnt exist");
      }

      if ((find_flags & REQUIRE_FILE) && !S_ISREG(st.st_mode))
        throw NotFoundError(asset_name + " is not a file");

      if ((find_flags & REQUIRE_DIR) && !S_ISDIR(st.st_mode))
        throw NotFoundError(asset_name + " is not a dir");

      return asset;
    }

    std::string Resolver::operator[](const std::string& asset_name) const
    {
      return get(asset_name, REQUIRE_FILE);
    }

  }
}
