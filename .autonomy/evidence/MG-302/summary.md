# MG-302 evidence summary (agent worktree, base e6372543a118af25b01db88145dc710e148ffac8, uncommitted feature changes)

Host: Windows 11, MSVC (VS 2022 toolset), Qt 6.11.1 msvc2022_64, Python 3.12.

| Step | Command | Exit | Log | SHA-256 |
|---|---|---|---|---|
| red phase (before script existed) | `python -I tests/scripts/test_ux_inventory.py; python -I scripts/ux_inventory.py check` | 1 / 2 | red-phase.log | 21319412c9aa5b0d71622e95b5cf6d100942c8aa8783a398c92dcf1d20be470f |
| configure | `cmake --preset windows-msvc` | 0 | configure.log | ceb2587885babec871607c1c2d15d2822566178bf970f578c5fbe8b6f49075ef |
| release build (/W4 /WX) | `cmake --build --preset windows-msvc-release -j 8` | 0 | build-release.log | 69baf036ae7de4046e6a1031ade844f77b386f3b55acb4411eeb98387d490c49 |
| targeted tests | `ctest --preset windows-msvc-release -j 8 -R <ux., studio.startup, governance.research, test_composer_workbench, test_studio> (10/10 pass)` | 0 | ctest-targeted.log | b1da7a6af6475d1f80540efece308210f6722310d9b9de4fe8af70c2df480fbf |
| regression tests | `ctest --preset windows-msvc-release -j 8 -R gui panels, policy., docs., governance.architecture/active_scope (20/20 pass)` | 0 | ctest-regression.log | b70756e77714be3d197c1c05640375ea844e5a92179e42451ecdf61ffcf65152 |
| drift + reference negative demo | `tamper inventory.json / add invented ref, run check, restore` | 1,1,0 | drift-negative.log | 4030fe2df08b37f7942d32e5851c39f06d724ea09649e27ae0f5a8ab9704f25d |
| core configure | `cmake --preset windows-msvc-core` | 0 | core-configure.log | b0547026de784abf799f780c3dc5087e3e3c482808b71a827d4714dd7ba29b88 |
| core build | `cmake --build --preset windows-msvc-core-debug` | 0 | core-build.log | b0cfb5df9cdd6b9af6c0e3b2ef01617a82c9180d89f5a1b8f916cba9c987c883 |
| core tests | `ctest --preset windows-msvc-core-debug (222/224; 2 pre-existing governance.quality_gate failures from forbidden terms in autocreator.md, .autonomy/ledger.json and docs/round3/ledger-append.json at base e637254; no MG-302 file flagged)` | 8 | core-ctest.log | d6a967ec0316d91bd7c8974ee0239a49aed697098c9e373323f0697c965398f5 |

Debug build and Debug tests not run (lead speed rule 2026-11-30: lead gate and CI compile Debug).
Screenshots: 17 actual captures (windows platform, window never shown on the desktop), all <= 200 KB, committed under docs/round3/ux/screenshots with manifest.json hashes. No human evaluation, no owner walkthrough performed.
