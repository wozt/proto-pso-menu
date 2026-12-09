# PsoApp runtime (0984a)

`pso-app` is an additive library built on `psomenu` and `pso-gles`. Existing applications need not migrate. The standalone runtime owns SDL and its window, renderer, input, Cyber resources, and persistence. It calls a drawing callback between `pso_begin` and `pso_end`; return false to quit. The callback owns its state. Do not initialize SDL again, clear, swap, or nest another runtime in that callback.

## Build an external application

Install with `meson install -C build` (with appropriate permissions). Copy `examples/app_runtime.c` outside this repository.

```sh
cc -std=c11 app_runtime.c $(pkg-config --cflags --libs pso-app) -o my-app
./my-app
```

Assets are resolved using `config.assets`, then `PSO_MENU_ASSET_DIR`, then the installation data directory. `--assets` is an option of the sample. `--smoke` exercises the SDL software path without saving geometry. `--gl-smoke` requires GLES. The factory preset is read from disk; its values are not copied into the runtime. An unavailable alpha visual falls back to opaque rendering; an unavailable GLES context falls back to SDL unless `require_gles` is set.

This first API deliberately covers a single standalone window and a frame callback. Asset managers, application manifests, custom event hooks, text-entry services, per-app zoom preferences and launcher migration are later work. Touch coordinate translation and CHiQ integration are not implemented.
