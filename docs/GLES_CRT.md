# GLES CRT presenter

Reference: wozt/miniconsole, miniconsole_gl_shader.inc.c and shaders/zfast_crt_geo_terminal.glsl.
The demo draws the 1920x1080 scene with SDL software rendering into RGBA32, uploads it to GLES2, and presents using the real vertex/fragment program. F2 toggles the full-frame effect; F1 hides UI and disables the shader, preserving calibration. Horizontal panel material is independent. MASK_DARK is always zero. No fake CRT overlay is used in the demo. Old pso_crt API remains for compatibility only.

The shader is a port of MiniConsole's zfast-style variant, not the original RetroArch upstream shader. The loader handles its two stages and known uniforms, not arbitrary presets or multipass chains. Run from repository root. Full-frame scope only; alpha-preserving menu-only post-processing is deferred. The CHiQ integration must benchmark software rendering and 8.3 MB texture uploads; ideally use host GLES textures/FBOs directly. If GLES initialization fails, native SDL is used without CRT.
