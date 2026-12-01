# PSO Menu — CRT Sweet Spot

## Reference preset

Visually validated CRT preset — December 1, 2026.

Native rendering resolution: 1920 × 1080.

This preset is the reference visual standard for PSO Menu.
Future changes must preserve its appearance and parameter behavior.

## CRT Effects

| Parameter | Default |
|---|---:|
| Dogway GLSL | ON |
| Tunable profile | ON |
| Scanline x10 | 20 |
| Mask intensity | 10% |

## Analog Effects

| Parameter | Default |
|---|---:|
| Rare jitter | 22% |
| Tuned flicker | 2% |

## Beam & Blur

| Parameter | Default |
|---|---:|
| Cross intensity | 80% |
| Cross frequency | 95% |
| Cross softness | 25% |
| Virtual lines | 120 |
| Sharpness | 40% |

## CRT Geometry

| Parameter | Default |
|---|---:|
| Warp X | 0.0276 |
| Warp Y | 0.0414 |
| Vignette | 100% |
| Corner | 0.0001 |

## CRT Color

| Parameter | Default |
|---|---:|
| Gamma | 115% |
| D93 phosphor | 0% |
| Beam compensation | 60% |

## Preservation rules

- Enable the Tunable profile by default.
- Preserve the original Dogway GLSL shader.
- Preserve the adjustable cross pattern.
- Preserve neutral colors without forced D93 tint.
- Keep rare jitter independent from CRT processing.
- Keep panel material independent from CRT processing.
- Maintain native Full HD rendering.
- Reset operations must restore this reference preset.
- Do not silently change these values during refactoring.

## Validation

    meson compile -C build
    meson test -C build --print-errorlogs
    ./build/pso-demo --gl-smoke
    ./build/pso-demo --gl-tuned-smoke

Visual comparison remains mandatory after shader changes.
