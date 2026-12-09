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

## Extended runtime (0984b)

`pso_app_run_ex` adds init/event/draw/shutdown hooks without changing the layout of `PsoAppConfig` or the legacy entry point. The borrowed `PsoApp` exposes the UI, window, renderer, actual backend and alpha capability. Init can return false; shutdown still runs once before resources are destroyed. A draw return of false or `pso_app_quit` stops the loop. Raw SDL events may be consumed except essential host bookkeeping. Consumed primary releases and focus loss cancel captures. Do not retain context or textures after shutdown.

`pso_app_asset_path`, `pso_app_texture` and `pso_app_font` share asset resolution. Texture cache capacity is 128, fixed with no eviction. The font helper changes the UI font, not the Cyber atlas. Paths reject parent components; this is not a sandbox (absolute paths and symlinks are supported). Integer preferences are per application and explicitly saved, with atomic rename. Hidden smoke runs do not read or write preferences. No general string store or backend vtable yet.

Run `./build/pso-app-services-example --assets .`; the slider is restored after exit. Existing launcher and demo are intentionally unchanged until migration.
