#ifndef PS_SG_SCALE_SPRITE_HH
#define PS_SG_SCALE_SPRITE_HH

#include "../actor.hh"

namespace Ps {
  namespace Sg {

    class Inset;

    /* Slices a sprite into a tic-tac-toe board.  The actor can be resized, and 
     * the edges will be scaled so that corners are maintained without 
     * distortion, and edges are scaled along their axis.  The center rectangle
     * (the area in content_rect() will expand both ways.
     */
    class ScaleSprite: public Actor
    {
    public:
      ps_sg_actor(ScaleSprite, Actor, "Ps::Sg::ScaleSprite");

    public:
      ScaleSprite(Actor* parent,
                  Rect geometry,
                  const std::string& file,
                  Inset inset);

      ~ScaleSprite();

      void  set_inset(Inset inset);
      Inset inset() const;

      Rect  content_rect() const;

      void  set_content_size(const Size& sz);
      Size  content_size() const;

      /* The minimum size this object can be without weird overlapping edges,  
       * implies a zero content-size. */
      Size  minimum_size() const;      
    public:
      void bind_shader(const Matrix4& mvp) const;
      void paint();
      void set_geometry(const Rect&);
      void set_opacity(Float);

    private:
      struct Impl;
      Impl* impl;
    };


    class Inset
    {
    public:
      Inset(Float horizontal, Float vertical)
        : tl(horizontal, vertical), br(horizontal, vertical)
      {

      }

      Inset(Vec2 top_left,
            Vec2 bottom_right)
        : tl(top_left), br(bottom_right)
      {
        ;
      }

      Rect to_rect(const Rect& in)
      {
        return Rect(in.top_left() + tl, in.bottom_right() - br);
      }

      Inset(const Inset&) = default;
      Inset& operator=(const Inset&) = default;

    public:
      Vec2 tl;
      Vec2 br;
    };


  }
}

#endif

