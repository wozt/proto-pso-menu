# HD canvas

The demo now uses a native 1920x1080 logical canvas and a 36 px TrueType font. SDL renders primitives and glyph textures at native 1080p; it does not upscale a 960x540 offscreen texture. The host still owns its renderer and logical size. Use SDL_RenderSetLogicalSize(renderer, 1920, 1080) in the host if appropriate. SDL scales the logical canvas for other output sizes; native 4K glyph rasterization is not yet implemented. Panel scanlines remain 3 logical pixels apart and jitter remains one logical pixel. Widget chrome now assumes HD coordinates.
