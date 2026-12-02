# SDK 1.0 finalisation status

This file is a factual hand-off log for patches 0957–0961. It records completed
work and commands that were actually run; it is not a release claim.

## Baseline

- Starting revision: `97a4f84699f21ccc320285b3610d8f320ad99cf9` (0956).
- Working tree: clean.
- Cyber reference projection: frozen by requirement; optimisation work must
  use the exact 0956 projection functions.

## 0957 — complete

- [x] Public reusable Cyber Background component and geometry cache.
- [x] GLES2 presenter uniform cache.
- [x] Reproducible Software benchmark and recorded measurements.

## 0958–0961 — in progress

- [ ] GLES transparent overlay composition and pixel tests.
- [ ] UI/terminal/input finalisation audit.
- [ ] Optional-feature and ARM64 build matrix (CI expanded; Legacy ARM64 compile and native feature-off tests passed; GLES2 ARM64 pending).
- [ ] Documentation, examples, release-candidate metadata and licence audit.
