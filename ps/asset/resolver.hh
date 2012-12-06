#ifndef PS_ASSET_RESOLVER_HH
#define PS_ASSET_RESOLVER_HH

#include <stdexcept>
#include <string>

namespace Ps {
  namespace Asset {

    class Error;
    class NotFoundError;

    class Resolver
    {
    public:
      enum FindFlags {
        REQUIRE_EXIST = 1 << 0,
        REQUIRE_FILE  = 1 << 1,
        REQUIRE_DIR   = 1 << 2,
      };

      /* Creates a resolver based on application location */
      Resolver();

      Resolver(const Resolver&);
      virtual Resolver* clone() const;
      virtual ~Resolver();

      /* Creates a sub-resolver with an offset. */
      Resolver(const Resolver&, const std::string& offset);

      /* Generates an explicit resolver on base, with an optional offset.
       * base can be a file, in which case its parent directory is used. */
      explicit Resolver(const std::string& base,
                        const std::string& offset = "");


      /* Returns a resolver based on the application location */
      static Resolver      from_bin(const std::string& offset = "");

      /* Set's the base/root directory to base.  if test is set, the normal
       * validations on the base are done. */
      void                 set_base(const std::string& base, bool test = true);
      std::string          base() const;

      /* retrieves a location.  NotFoundError is thrown if a requirement in
       * find_flags is not met. */
      virtual std::string  get(const std::string& file,
                               unsigned find_flags = REQUIRE_FILE) const;

      /* alias: get(file, REQUIRE_FILE) */
      std::string          operator[](const std::string& file) const;

    private:
      struct Impl;
      Impl*  impl;
    };

    class Error: public std::runtime_error
    {
    public:
      Error(const std::string& s)
       : std::runtime_error(s) {}
    };

    class NotFoundError: public Error
    {
    public:
      NotFoundError(const std::string& s)
       : Error(s) {}
    };

  }
}

#endif
