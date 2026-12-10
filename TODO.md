1. Core Framebuffer & Compositing
[/] Context lifecycle (GraphicsInit, GraphicsClear, GraphicsShutdown)
[/] Clipping (GraphicsSetClipRect, GraphicsResetClipRect) & offscreen blitting (GraphicsBlit)
[] Alpha blending — standard SrcOver blending so translucent colors, icons, and text composite cleanly instead of overwriting pixels
[] Framebuffer resize (GraphicsResize) — needed for resizable windows
[] Anti-aliasing (later) — smooth lines, circles, and rounded corners for crisp UIs
2. Primitives
[/] Pixel, Line, Rect, Triangle, Polygon, Circle, Cubic Bézier
[] Rounded rectangles (GraphicsDrawRoundedRect) — bread and butter for UIs
[] Stroke width & optional fill/border — e.g., skipping border/fill cleanly when Alpha == 0
[] 2D transforms (optional) — translate/rotate/scale helpers for games and vector graphics
3. Textures & Sprites (API/Textures.*)
[/] Texture handle/struct storing Width, Height, and pre-packed ARGB pixels (with proper FreeTexture)
[/] Texture blitting — 1:1 blit, sub-rectangle blit (for sprite sheets & icon atlases), scaled blit, and alpha-blended blit
4. Text & Fonts (API/FontRender.*)
[] Font loading + glyph cache (e.g. stb_truetype.h or FreeType)
[] DrawText + MeasureText — returning pixel width/height/line-height is essential for UI layout, buttons, and code-editor cursors
5. Packaging & Polish
[] Library build target — compile API/ into a reusable static library (libDGL.a / DGL.lib) so projects like Vadex can link it cleanly without copying .cpp files
[] Platform demos — Win32 ✅, X11 ✅ (Wayland / macOS when needed)
[] Docs & tests — keep DOCS/ synced with the real API and keep a visual test/demo app exercising every feature