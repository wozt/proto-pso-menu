# 1.0.0-rc1 release checklist

The source and ABI are prepared as `1.0.0-rc1`; the installed shared libraries
use ABI major 1. This is not a published distribution release.

Before tagging or publishing, the project owner must:

1. Confirm that no original PSO atlas is included without verifiable permission.
2. Run the PC manual checklist in `PATCH_0967.md` and review `FINALIZATION_STATUS.md` and inspect the
   packaged install on the intended distribution targets.
3. Review the GitHub Actions workflow for the candidate revision and attach
   the produced artifacts to a release only after the preceding decisions.

The original project is now GPL-3.0-only; retained GPL-2.0-or-later shader
sources are compatible with GPLv3. See `LICENSE` and `THIRD_PARTY_NOTICES.md`.

Manual PC confirmation should also switch each Frame rate limit mode, verify
that the top-right counter reports measured rather than target FPS, and confirm
that the VSync fallback message is understandable on unsupported renderers.
It should also verify UI Scale at 50%, 100%, 150% and 200%, including Ctrl+
wheel, pointer hit targets, a nested modal and the terminal popup.

The CHiQ TV remains outside this software release gate.
