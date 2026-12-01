# Native render resolutions and popup hover

Use `pso-demo --resolution 480p|720p|1080p|1440p` (default 1080p).
Aliases: `--480p`, `--720p`, `--1080p`, `--1440p`, `-r 720p`.
The initial window, SDL software surface and GLES source texture use the selected size.
The UI retains its 1920x1080 logical coordinate system. Resizing the window changes the output viewport, not the source surface. HiDPI can also change the drawable size.
The CLI selection does not modify saved presets or shaders.
Popup hover persists across frames until the pointer leaves the item or keyboard/controller navigation takes over. Clicking commits the selection.
