# MG-579 Release and packaging docs - evidence

Worktree agent run, 2026-12-01, on the branch after MG-571 (merged with main at e1400e0f). Documentation and tooling
only: no C++ or install-rule change, no package rebuild, no publication, no tag. CMake configured (Release preset) to
register the new CTests; nothing was built.

Built:
- `docs/release/packaging.md`: package build (install, cpack ZIP), layout, executables, never-shipped items, known gaps
  (workspace CLI `midigenesis_ws` and MCP server `midigenesis_mcp` built but not installed; optional OpenGL DLLs
  unverified until the next staged package), Qt modules in three groups checked against the build, owner decisions
  OD-1..OD-5 (OD-1 written offer through an issue in the GitHub repository; OD-2 verify then ship, with Microsoft's
  central-deployment recommendation recorded as an owner option), a separate "Owner-only checks" section (Hyper-V
  clean VM script, Windows Sandbox procedure, power cut, MIDI devices, GPU, speakers, Narrator, distribution rights; all
  owner-pending), and the pre-release sequence (owner authorization first).
- README: research preview, release on hold, actual Round 3 status (no longer "planned, not implemented"), REAPER import
  observed (MG-104/MG-295), CI described as a workflow with its recorded verdict in the release readiness report, Studio
  2.0 summary with links to the Round 3 guides, release and packaging row in the documentation table.
- `docs/guides/build.md` (optional modules, packaging pointer, hold), Round 3 amendments in
  `docs/licenses/packaging-review.md` and `review-register.md` (MG-429 optional OpenGL modules).
- `scripts/release_docs_check.py` (+ `--self-test`, 21 planted defects); CTest `governance.release_docs`,
  `governance.release_docs_negative`. Sources S970..S972; research note `docs/round3/research/mg-579-release-and-packaging-docs.md`.

Files:
- `red-phase.log`: checker before `docs/release/packaging.md` existed (exit 2, missing input); `red-phase-empty-doc.log`:
  with an empty document and the uncorrected README (31 violations, exit 1).
- `release-docs-check.log` (OK), `self-test.log` (21/21), `docs-links.log` (`docs_check.py --only links,models`: 1463
  links, 0 defects; the main checkout's Release `midigenesis.exe` was passed only because the tool requires one, no
  command ran).
- `ctest-governance-docs-research.log`: `^(governance|docs|research)\.` on a configure-only tree, first run: 76/82. The
  workspace oracles and docs.check/docs.check_negative need built executables (not present in a configure-only tree).
  `governance.final_reconcile` failed in that run because the first draft added a Windows Sandbox section to
  `docs/guides/owner-validation.md`, whose SHA-256 is pinned as MG-299 real-validation evidence; the edit was reverted
  and the procedure moved into `docs/release/packaging.md`. `ctest-targeted.log` after the fix: 20/20
  (final_reconcile, release_*, distribution, owner_scripts, research).
- `analyze.md`: /speckit-analyze report (0 critical, 0 high).

Not done (owner or lead): a staged package rebuild with `check_package.py --launch`, `sbom.py`, `distribution_check.py`
(needed before any release; would confirm the OpenGL DLLs); clean-VM and device checks (owner-only). A counts run of
`docs_check.py` against the main checkout's build reported 70 MCP tools against 69 documented; that build is not this
tree, so it was not acted on (the lead's gate runs `docs.check` on its own build).
