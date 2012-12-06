#if PS_ENABLE_BATCH

#ifndef PS_SG_BATCH_HH
#define PS_SG_BATCH_HH

#include <ps/geom/matrix4-stack.hh>
#include <ps/backend/gl.hh>

#include <vector>
#include <iosfwd>

namespace Ps {
  namespace Sg {
    
    class Actor;
    class ActorList;

    /* Adjacent actors which have the same BatchKey can be combined. */
    class BatchKey {
    public:
      BatchKey(Gl::FormatCode format_code,
               unsigned       shader_handle,
               unsigned       texture_handle)
       : format_code(format_code),
         shader_handle(shader_handle),
         texture_handle(texture_handle)
      {
        ;
      }

      static BatchKey null()
      {
        return BatchKey(Gl::FORMAT_CODE_INVALID, 0, 0);
      }

      bool operator==(const BatchKey& rhs) const
      {
        return format_code == rhs.format_code
                && shader_handle == rhs.shader_handle
                && texture_handle == rhs.texture_handle;
      }

      bool operator!=(const BatchKey& rhs) const
      {
        return !(*this == rhs);
      }

    public:
      Gl::FormatCode format_code;
      unsigned       shader_handle;
      unsigned       texture_handle;
    };

    ::std::ostream& operator<<(::std::ostream&, const BatchKey& rhs);

    /* Batch does all its work in the constructor and draws immediately. */
    class Batch
    {
    public:
      Batch(const ActorList& actors, Matrix4Stack& mat4);

      /* can_batch applies further restrictions on when an actor can be batched
       * based on what we support.  For example, right now, we can't batch 
       * Actors that clip, or non-leaf actors */
      static bool can_batch(Ps::Sg::Actor* actor);

      template<typename T>
      std::vector<T>& array()
      {
        assert(dest != nullptr && dest_type == T::format_code);
        return *(static_cast<std::vector<T>*>(dest));
      }

    private:
      void process_group(Actor*,
                         Matrix4Stack&);

      void process_group(const BatchKey& key,
                         ActorList&,
                         Matrix4Stack& st);
      
      void collect_and_draw(const BatchKey&,
                            const ActorList&,
                            Matrix4Stack&);

      template<typename T>
      void collect_and_draw_with_format(const BatchKey&,
                                        const ActorList&,
                                        Matrix4Stack&);
    private:
      Gl::FormatCode dest_type;
      void*          dest;
    };

  }
}

#endif
#endif
