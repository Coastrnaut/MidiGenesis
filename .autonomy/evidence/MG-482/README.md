# MG-482 Unified provider factory - evidence

Worktree agent run, 2026-11-30. Base revision ffcaa6c (main at start). Main was merged into the branch before the final
build (`git merge main`). The predecessor MG-481 is pending; the feature was moved forward as a P0 provider-pipeline
prerequisite (autocreator.md section 7), and that divergence is recorded in the spec and plan.

- `red-phase-arch.log`: the new architecture tests (planted bypasses, ADR listing) were written before the checker
  extension and failed (5 failures, 1 error).
- `red-phase-build.log`: `test_provider_factory` failed to compile (C1083, `midigenesis/qt/provider_factory.h`
  missing). The factory sources had been drafted alongside the tests; they were moved out of the tree for this red
  build and restored afterwards. The log is honest about that order.
- `configure.log`, `build-release.log`: Release build (/W4 /WX). Per the lead's speed rule of 2026-11-30 the Debug build
  is not run in the worktree; the lead gate and CI compile it.
- `ctest-release-targeted.log`: the new suites (`test_provider_factory`, `test_provider_entrypoints`), the architecture
  and research governance tests, and the provider, consent, budget, key-file, studio, composer-session, provider-studio,
  smoke-tool and hybrid-run regression suites.
- `arch-check.log`: `scripts/arch_check.py` clean on the real tree, plus the unittest negatives.
- `research-check.log`: `scripts/research_check.py` with sources S400-S403.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset (no core change in this
  feature; it is run as the boundary proof).

Design notes for review:
- **Destruction order (convergence T022).** A composer-session chain now carries a consent gate registered on the
  window's `ConsentStore`. `MainWindow::~MainWindow` deletes the composer session panel (which waits for its run)
  before the store is destroyed. Without this, Qt would delete the panel as a child widget after the members, and the
  gate's destructor would touch a destroyed store. This showed up as a heap-corruption crash in
  `test_provider_entrypoints` and was fixed before the logs above.
- **Pre-existing failure, not caused by this feature.** `governance.round2_audit` fails on the merged main with
  "ERROR MG-299: stale evidence: spec/plan changed after gated revision d824273235 (1ec8644)". Commit 1ec8644 is a
  main commit for MG-299. This feature touches no MG-299 files.

No real network was used. Every adapter in the new tests is a scripted mock installed through the factory's test seam,
or a real adapter in offline network mode, which refuses before any connection exists. Mock results are protocol
evidence only, never a real model result. Keys are fake test strings containing FAKE; no key file of the owner was
opened.
