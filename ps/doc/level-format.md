Ps Level Documentation
======================

Ps uses SVG as its level format.  It's goal isn't to take an arbitrary SVG and
"spring it to life" (though that often works), but to have a mature,
comfortable level editor (Inkscape) that just happens to use SVG as its native
format.

SVG Format Support:
-------------------

Supported features:

  * All SVG shapes/path types
  * Solid and linear/radial gradient fills (forces the Cairo renderer)
  * *No strokes* (support is typically `#ifdef`'d out for speed, when enabled,
               forces the Cairo renderer)
  * *No clips or masks*

Layers:
-------

As an extension over the SVG vocabulary, Inkscape has "layers".  Technically, a
layer is just a `<g inkscape:groupmode="layer" label="layer-name">`.  Ps
uses layers in its Level and Character formats.  Inkscape's UI makes it much
easier to set a layer's `label` than its `id`, so while Ps normally locates
special objects by `id`, if you need to give a layer a particular name, Ps will
be looking for it by `label`, not `id`.

Elements that are parented directly by a layer are special.  The engine sees
these as the logical "objects" of the level.  For example, if you draw a car,
using dozens of shapes and strokes, group it together and place it under a
layer.  Ps will see the object as the car you drew, not each and every
individual element that constitutes the car.

Ps levels only have one required level: `midground`.  This is where the
characters interact.


Object Attributes:
------------------

Objects are given attributes via the `<desc>` element.  In Inkscape, you can
edit the `<desc>` by right clicking your object, selecting "Object Properties".
`<desc>` corresponds to the "Description" text box of that dialog.  `<desc>` is
parsed as CSS `style` type pairs, e.g., `physical: 0;`.

Although Inkscape has no UI to present it, Ps also acts on the `<desc>` of
Layers.  See below for `depth` as an example.


Physical Attributes:
--------------------

--------------------------------------------------------------------------------
Property      Description
------------  ------------------------------------------------------------------
`physical`    Objects on the midground layer are physical by default.  To make
              an object display-only, set `physical` to false.

`fixed`       Objects are `fixed` by default, which means they never move, and
              are fixed in space.  To make an object respond to forces upon it,
              set `fixed` to false.

`density`     An object's mass is set by examining its generated size, as it
              relates to this `density` value.  Default is `1.0` (kg/m^3).  See
              below regarding Physics vs. Graphical scale.

`friction`    Set to a floating point number.  This applies to both fixed and
              dynamic objects.

`shape`       The graphical shape presented to the physics engine does not have
              to match the shape you drew.  `shape` property can be specified to
              one of:

                 * `box`:     The bounding box of the object.
                 * `circle`:  The bounding circle of the object
                 * `hull`:    The convex hull of the object
                 * `outline`: Pretty much the exact shape you drew.  This can be
                              expensive if you do not also use the `simplify`
                              property (below).

`simplify`    If an object has `outline` mode, curves can generate a large
              amount of vertices which will put stress on the physics engine.

              The "simplify" property (default: 1.0) removes all vertices of
              your physical shape that do no contribute at lease "simplify"
              pixels to the graphical shape.  Be as aggressive as possible with
              this for best performance.  There is no point in ever setting this
              beneath its default value, as we'd be talking about sub-pixel
              physical vertices.


              Even though this is described as primarily an attribute for
              "outline"-mode objects, it can be applied to any physical object.
              The simplify filter is ran on all generated polygons BEFORE
              transforming them into their destination shape.
--------------------------------------------------------------------------------

Graphical Attributes:
---------------------

--------------------------------------------------------------------------------
Property   Description
---------- ----------------------------------------------------------------------
`render`    Ps has two renderers:

            `cairo`: A texture/raster renderer.  It renders the object and
                     saves it to a bitmap texture.  For large objects, this
                     will take far too much memory to be useful. `cairo`
                     supports gradients, and when the engine is compiled with
                     strokes, all sorts of complex stroke features.
            `cogl`:  Cogl generates GL primitives for each shape in the object.
                     It does not support strokes or gradients, but trades off
                     memory usage for slightly higher CPU usage.  This is the
                     `render` property which should be used for large, static
                     level shapes.
            `auto`:  The engine tries to decide what renderer to used based on
                     the object's size, and SVG features used.  It will display
                     a warning if it has to choose the "less of two evils", for
                     example, a 2000x2000 pixel gradient.  This is the default.


`depth`    `depth` makes it really easy to get some very cool 3D depth effects.
            This option is computationally inexpensive, so it will not slow down
            the level at all (all object have depth if it's been set or not, so
            make use of it when you want it).

            By default, `depth` is set to `0`.  This puts an object absolutely
            flat against its layer.  Increasing depth will move the object
            toward the screen, and decreasing it will push it away from the
            viewer.

            An important fact to keep in mind: Depth does NOT effect the z-order
            of two overlapping actors.  The z-order is ALWAYS defined by the SVG
            drawing order (e.g., the same relative overlap the object has in
            Inkscape).  So if you have an object A in front of object B, there
            is no amount of negative `depth` you can apply to have B appear in
            front of A.  Object A will simply appear to be further and further
            into the background, while atop of B.  Doing something along these
            lines looks weird, so don't do it.

            All `depth` values on objects are specified in relation to their
            containing Layer.

            Layers also have `depth`, which is defined in relation to the
            `midground` layer.  To push a background far behind the midground,
            give it a large, negative depth.  This produces an awesome parallax
            effect.  The same "z-order" vs. `depth` rules apply here.  Keep in
            mind, the further back you push a layer via. `depth`, the larger it
            must become in relation to the miground layer.

            Also, the further you press `depth` values away from `0.0`, the more
            extreme Ps will render you level vs. Inkscape or a normal
            SVG viewer.

--------------------------------------------------------------------------------