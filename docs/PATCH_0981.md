# 0981 — Native PSO windows

`pso_native_window.h` exposes caller-owned SDL2 native window decoration. Initialize after creating the window, enable only when SDL hit testing succeeds, route raw events before application input, draw after UI, detach before destroying the window. Existing internal `PsoWindow` remains unchanged.

Demo: Appearance / Custom PSO decoration. Transparent demo mode enables chrome automatically. TV launcher enables it outside smoke mode. The Silver palette is used for a thin, non-filling border. Native hit testing delegates dragging/resizing to SDL/window manager.

The canvas remains aspect-preserving at 1920x1080; fully responsive reflow and geometry cookie belong to 0982. Native KDE behavior requires manual verification, including resizing, title buttons, and switching screens. Unsupported hit testing keeps system decorations.
