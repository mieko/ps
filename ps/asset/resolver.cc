#include "resolver.hh"

#include <algorithm>
#include <functional>
#include <cstdio>
#include <cassert>
#include <cstdio>

#if defined(__unix__) || defined(__APPLE__)
  #include <sys/types.h>
  #include <sys/stat.h>
  #include <sys/unistd.h>
  #include <libgen.h>
#endif

#if defined(__APPLE__)
  #include <mach-o/dyld.h>
  #include <CoreFoundation/CoreFoundation.h>
#endif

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
          std::copy(begin(base), end(base), buf);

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

    Resolver Resolver::from_bin(const std::string& offset)
    {
      #if defined(__APPLE__)
        CFBundleRef main_bundle = CFBundleGetMainBundle();
        CFURLRef url = CFBundleCopyBundleURL(main_bundle);
        unsigned char buf[PATH_MAX];
        CFURLGetFileSystemRepresentation(url, true, buf, sizeof(buf));
        CFRelease(url);

        std::string base = std::string((const char*) buf);
        return Resolver(base, offset);

      #elif defined(__unix__)
        const char* templates[] = {
          #if defined(__linux)
            "/proc/%d/exe",
          #endif
          #if defined(BSD)
            "/proc/%d/file",
          #endif
          0
        };

        for (const char** test = templates; *test; ++test) {
          char self_link[FILENAME_MAX] = {0};
          snprintf(self_link, sizeof(self_link)-1, *test, getpid());

          /* if it doesn't exist, or isn't a link, try next */
          struct stat sb;
          if (lstat(self_link, &sb) != 0 || !S_ISLNK(sb.st_mode))
            continue;

          ssize_t len = readlink(self_link, self_link, sizeof(self_link));
          if (len > 0) {
            /* we'll trust this is a useful path here.  Resolving it further
             * wouldn't allow bin links in development. */
            return Resolver(std::string(self_link, len), offset);
          }
        }
      #else
        #error "No implementation of Resolver::from_bin for platform"
      #endif

      throw Error("unable to determine application location");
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
