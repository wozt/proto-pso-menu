# PSO Menu Prototype

A small C11 SDL2 overlay toolkit inspired by Phantasy Star Online Blue Burst. All visuals are procedural; no original game assets are shipped.

## Build (Debian)

```sh
sudo apt install build-essential meson ninja-build pkg-config libsdl2-dev libsdl2-ttf-dev fonts-dejavu-core
meson setup build
meson compile -C build
meson test -C build --print-errorlogs
./build/pso-demo
```

Optional font: `./build/pso-demo /path/to/font.ttf`.
Keyboard arrows or controller D-pad navigate; Enter/A activates. Escape/B closes a choice list; F1 hides the overlay. Options has a Return button. Color bars and the grid are host-generated demonstration backgrounds, not calibrated test patterns.

See [integration contract](docs/INTEGRATION.md) before embedding the library.
