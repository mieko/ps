#if PS_ENABLE_BATCH

#include "batch.hh"
#include "actor.hh"
#include "screen.hh"

#include <ps/backend/mesh.hh>

namespace Ps {
  namespace Sg {

    ::std::ostream& operator<<(::std::ostream& os, const BatchKey& rhs)
    {
      os << "BatchKey(fmt: " << (int) rhs.format_code << ", "
                      "shader: " << rhs.shader_handle << ", "
                      "tex: " << rhs.texture_handle << ")";
      return os;
    }

    Batch::Batch(const ActorList& actors, Matrix4Stack& mat4)
      : dest_type(Gl::FORMAT_CODE_INVALID), dest(0)
    {
      if (actors.empty()) {
        return;
      }
      
      if (actors.size() == 1) {
        Actor* a = actors.front();
        mat4.push();
        a->visit(mat4);
        mat4.pop();
        return;
      }

      BatchKey key(BatchKey::null());
      ActorList group;

      for (Actor* actor: actors) {
        if (! can_batch(actor) || key != actor->batch_key()) {
          process_group(key, group, mat4);          
          key = actor->batch_key();
          group.clear();
        }
        group.push_back(actor);
      }
      process_group(key, group, mat4);
    }

    void Batch::process_group(Ps::Sg::Actor* actor,
                              Ps::Matrix4Stack& mat4)
    {
      mat4.push();
      actor->visit(mat4);
      mat4.pop();
    }

    void Batch::process_group(const BatchKey& key,
                              Ps::Sg::ActorList& group,
                              Ps::Matrix4Stack& mat4)
    {
      if (group.empty()) {
        return;
      } else if (group.size() == 1) {
        process_group(group.front(), mat4);
      } else {
        collect_and_draw(key, group, mat4);
      }

      group.clear();
    }

    bool Batch::can_batch(Actor* actor)
    {
      if (!actor->can_batch() || !actor->children().empty() || actor->clip()) {
        return false;
      }
      return true;
    }

    inline void Batch::collect_and_draw(const Ps::Sg::BatchKey& key,
                                        const Ps::Sg::ActorList& group,
                                        Ps::Matrix4Stack& mat4)
    {
      switch (key.format_code) {
        case Gl::t2f_c4f_v2f::format_code:
          collect_and_draw_with_format<Gl::t2f_c4f_v2f>(key, group, mat4);
          break;
#if ! PS_ENABLE_SHARED_SHADER
        case Gl::c4f_v2f::format_code:
          collect_and_draw_with_format<Gl::c4f_v2f>(key, group, mat4);
          break;
#endif
        default:
          assert(false);
      }
    }

    template<typename T>
    void Batch::collect_and_draw_with_format(const Ps::Sg::BatchKey& key,
                                             const Ps::Sg::ActorList& group,
                                             Matrix4Stack& mat4)
    {
      assert(! group.empty());
      assert(key.format_code == T::format_code);

      std::vector<T> buf;

      this->dest_type = key.format_code;
      this->dest      = &buf;

      for (auto& ac: group) {
        Matrix4Stack m;
        ac->apply_local_transform(m);
        ac->batch_append(*this, m);
      }
      this->dest_type = Gl::FORMAT_CODE_INVALID;
      this->dest = 0;


      group[0]->bind_shader(Screen::instance()->projection_matrix() * mat4);

      Gl::Mesh mesh;
      mesh.submit(buf.size(), &buf[0]);
      mesh.draw();
    }

  }
}

#endif