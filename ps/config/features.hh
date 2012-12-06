#ifndef PS_CONFIG_FEATURES_HH
#define PS_CONFIG_FEATURES_HH

/* Display */
#ifdef PS_DISPLAY_GLFW
  #define PS_DISPLAY_FILE        <ps/backend/display/glfw-display/glfw-display.hh>
  #define PS_DISPLAY             ::Ps::Backend::GlfwDisplay
#endif

#ifdef PS_DISPLAY_COCOA
  #define PS_DISPLAY_FILE        <ps/backend/display/cocoa-display/cocoa-display.hh>
  #define PS_DISPLAY             ::Ps::Backend::CocoaDisplay
#endif

#ifdef PS_DISPLAY_GLKIT
#  define PS_DISPLAY_FILE        <ps/backend/display/glkit-display/glkit-display.hh>
#  define PS_DISPLAY             ::Ps::Backend::GlkitDisplay
#endif

#ifndef PS_DISPLAY
#  error "No PS_DISPLAY was selected"
#endif

/* Texture Loader */
#ifdef PS_TEXTURE_LOADER_CAIRO
  #define PS_TEXTURE_LOADER_FILE <ps/backend/texture-loader/cairo-texture-loader.hh>
  #define PS_TEXTURE_LOADER      ::Ps::Backend::CairoTextureLoader
#endif

#ifdef PS_TEXTURE_LOADER_CORE_GRAPHICS
  #define PS_TEXTURE_LOADER_FILE <ps/backend/texture-loader/core-graphics-texture-loader.hh>
  #define PS_TEXTURE_LOADER      ::Ps::Backend::CoreGraphicsTextureLoader
#endif

#ifndef PS_TEXTURE_LOADER
#  error "No PS_TEXTURE_LOADER selected"
#endif

/* Text Render */
#ifdef PS_TEXT_RENDER_CAIRO
  #define PS_TEXT_RENDER_FILE    <ps/backend/text-render/cairo-text-render.hh>
  #define PS_TEXT_RENDER         ::Ps::Backend::CairoTextRender
#endif

#ifdef PS_TEXT_RENDER_CORE_TEXT
  #define PS_TEXT_RENDER_FILE    <ps/backend/text-render/core-text-text-render.hh>
  #define PS_TEXT_RENDER         ::Ps::Backend::CoreTextTextRender
#endif

#ifndef PS_TEXT_RENDER
#  error "No PS_TEXT_RENDER selected"
#endif

/* Pen/Canvas */
#ifdef PS_PEN_CAIRO
  #define PS_PEN_FILE            <ps/backend/pen/cairo-pen.hh>
  #define PS_PEN                 ::Ps::Backend::CairoPen
#endif

#ifdef PS_PEN_QUARTZ
  #define PS_PEN_FILE            <ps/backend/pen/quartz-pen.hh>
  #define PS_PEN                 ::Ps::Backend::QuartzPen
#endif

#ifndef PS_PEN
#  error "No PS_PEN selected"
#endif

/* Enables the (experimental) auto-batching.  Due to a memory allocation 
 * clusterfuck, this is typically not faster than a shit-ton of draw calls 
 * at the moment.  */
#ifndef PS_ENABLE_BATCH
# define PS_ENABLE_BATCH                       1
#endif

/* Some actors are rendered with textures, others not.  If enabled, non-textured
 * geometry will be sent to the GPU using the same shader as textured geometry, 
 * this entails binding a "dummy" white texture, and sending along texcoords for
 * geometry that doesn't need it.  The upshot is, we don't have to change 
 * shaders as often.  In a lot of game-like cases, this can actually bring the
 * per-frame shader changes down to zero.
 */
#ifndef PS_ENABLE_SHARED_SHADER
#  define PS_ENABLE_SHARED_SHADER              1
#endif

/* Enable Ps SVG parser and renderer */
#ifndef PS_ENABLE_SVG
  #define PS_ENABLE_SVG                        1
#endif

/* Enable SVG strokes (slower) */
#ifndef PS_ENABLE_SVG_STROKE
  #define PS_ENABLE_SVG_STROKE                 0
#endif

/* When Ps has to convert floats to integers, for example, when interfacing 
   with Clipper, this is the scale to to convert in and out. */
#ifndef PS_POINT_FLOAT_TO_INT_SCALE
  #define PS_POINT_FLOAT_TO_INT_SCALE  1000000.0
#endif

/* Epsilon for visual comparison */
#ifndef PS_PIXEL_EPSILON
  #define PS_PIXEL_EPSILON                 0.001
#endif

/* Default OpenGL texture atlas size */
#ifndef PS_DEFAULT_ATLAS_SIZE
  #define PS_DEFAULT_ATLAS_SIZE             1024
#endif

/* Max OpenGL texture atlas size */
#ifndef PS_MAX_ATLAS_SIZE
  #define PS_MAX_ATLAS_SIZE                 2048
#endif

/* Default OpenGL texture depth  */
#ifndef PS_DEFAULT_TEXTURE_BPP
  #define PS_DEFAULT_TEXTURE_BPP              16
#endif

/* Enable OpenAL SFX */
#ifndef PS_ENABLE_SFX
  #define PS_ENABLE_SFX                        1
#endif

/* Size (in bytes) to use for sound buffers */
#ifndef PS_SFX_BUFFER_SIZE
  #define PS_SFX_BUFFER_SIZE            (32*1024)
#endif

#ifndef PS_DEBUG
  #ifndef NDEBUG
    #define PS_DEBUG 0
  #else
    #define PS_DEBUG 1
  #endif
#endif

#endif
