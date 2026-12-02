# 1.0.0-rc1 release checklist

The source and ABI are prepared as `1.0.0-rc1`; the installed shared libraries
use ABI major 1. This is not a published distribution release.

Before tagging or publishing, the project owner must:

1. Select and add a project-wide licence compatible with preserved third-party
   notices, including the GPL-2.0-or-later shader sources.
2. Confirm that no original PSO atlas is included without verifiable permission.
3. Run the PC manual checklist in `FINALIZATION_STATUS.md` and inspect the
   packaged install on the intended distribution targets.
4. Review the GitHub Actions workflow for the candidate revision and attach
   the produced artifacts to a release only after the preceding decisions.

Manual PC confirmation should also switch each Frame rate limit mode, verify
that the top-right counter reports measured rather than target FPS, and confirm
that the VSync fallback message is understandable on unsupported renderers.

The CHiQ TV remains outside this software release gate.
