#!/bin/sh
set -eu

build=$1
source=$2
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT HUP INT TERM

meson install -C "$build" --destdir "$stage" >/dev/null
test -n "$(find "$stage" -path '*/share/proto-pso-menu/assets/pso-glyph-demo-atlas.bmp' -print -quit)"
pc=$(find "$stage" -name psomenu.pc -print -quit)
test -n "$pc"
pkgdir=$(dirname "$pc")
libdir=$(dirname "$pkgdir")
out="$stage/pso-installed-consumer"
flags=$(PKG_CONFIG_PATH="$pkgdir" pkg-config --cflags --libs psomenu)
# Only the library being installed belongs in the staging root.  SDL remains a
# system dependency and must not be rewritten beneath that temporary prefix.
flags=$(printf '%s\n' "$flags" | sed "s|-I/usr/local|-I$stage/usr/local|g;s|-L/usr/local|-L$stage/usr/local|g")
# shellcheck disable=SC2086 # pkg-config intentionally supplies compiler words.
${CC:-cc} -std=c11 "$source/examples/minimal.c" $flags -o "$out"
PSO_FONT=/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf \
SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software LD_LIBRARY_PATH="$libdir${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" \
    "$out"

appflags=$(PKG_CONFIG_PATH="$pkgdir" pkg-config --cflags --libs pso-app)
appflags=$(printf '%s\n' "$appflags" | sed "s|-I/usr/local|-I$stage/usr/local|g;s|-L/usr/local|-L$stage/usr/local|g")
appout="$stage/pso-installed-app"
# shellcheck disable=SC2086
${CC:-cc} -std=c11 "$source/examples/app_runtime.c" $appflags -o "$appout"
preset=$(find "$stage" -path '*/proto-pso-menu/presets/sweetspot.conf' -print -quit)
test -n "$preset"
assets=$(dirname "$(dirname "$preset")")
SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software LD_LIBRARY_PATH="$libdir${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" \
    "$appout" --smoke --assets "$assets"
