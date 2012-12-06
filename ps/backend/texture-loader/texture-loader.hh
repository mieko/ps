#ifndef PS_BACKEND_TEXTURE_LOADER_HH
#define PS_BACKEND_TEXTURE_LOADER_HH

/* TextureLoader takes care of loading textures from disk, and expanding it
 * into memory.  It can optionally scale textures to a rectangle.
 *
 * After load() is called, the TextureLoader acquires the image data, 
 * (possilbly) scales it, and emits TextureLoadEvent.  This can happen either
 * synchronously or async.
 *
 * Make sure you are connected to TextureLoadEvent and TextureLoadFailEvent
 * before calling load().  When you get EITHER event with your user_data,
 * you should disconnect.  It is very possible for you to get events meant for
 * other clients if you do not discriminate on user_data.
 *
 * The `texture_info' property of TextureLoadEvent has the information you want,
 * including a pointer to the loaded surface, and original and scaled sizes.
 *
 * The data is only valid while the TextureLoader is emitting the event.  If you
 * need it for anything, copy it.
 *
 * Currently, regardless of the backend or file loaded, we guarantee results in
 * ARGB8888 format.
 *
 * To specify a scale, set a non-zero size argument to load().  Proportions are
 * not maintained unless you define "SCALE_PROPORTIONAL".
 */

#include <string>
#include <ps/geom/size.hh>
#include <ps/core/event.hh>

#include <ps/canvas/canvas.hh>

namespace Ps {
  namespace Backend {

    class TextureInfo
    {
    public:
      TextureInfo(Canvas* surface, const Size& original_size)
        : surface(surface), original_size(original_size)
      {
        ;
      }
      Canvas*  surface;
      Size     original_size; /* size as on disk      */
    };


    
    class TextureLoader: public EventSource
    {
    public:
      ps_event(TextureLoaderEvent);
      ps_event(TextureLoadEvent, TextureLoaderEvent,
               const TextureInfo&, texture_info,
               void*,              user_data);
      ps_event(TextureLoadFailEvent, TextureLoaderEvent,
               void*, user_data);

    public:
      virtual               ~TextureLoader() {};
      
    public:
      virtual std::string   name() const = 0;
      virtual bool          can_handle(const std::string& file) const = 0;

      virtual void          load(const std::string& file, void* user_data,
                                 const Size& size = Size()) = 0;
    };

    
  }
}

#endif
