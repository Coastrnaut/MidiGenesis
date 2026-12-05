# MG-845 (R6-269) evidence summary

Branch feat/mg-845-checks-ux-baseline at 17c5721af (contains main b3e423e8a). Offline, 0 USD, no provider calls.

| Step | Command | Exit | Log | sha256 |
|---|---|---|---|---|
| configure (final) | `cmake --preset windows-msvc` | 0 | configure-final.log | ccf9f6e8791678c7 |
| Release build (final, -j 8 below normal) | `cmake --build --preset windows-msvc-release -j 8` | 0 | build-release-final.log | 198726387d834df0 |
| full Release ctest (final, -j 8 below normal) | `ctest --preset windows-msvc-release -j 8` | 0 (1327/1327; no timeouts, no reruns) | full-release-ctest.log | ebacf38c8102753e |
| named + kept tests | `ctest -R "^(ux\.usability_baseline|ux\.wireframes|design\.tokens|governance\.r6_repo_check|core\.pianoroll_palette)"` | 0 (10/10) | new-ctest.log | 5ba3c1115ec6fe3b |
| governance/docs/ux/design after wording commit | `ctest -R "^(governance|docs)\.|^(ux|design)\.|^core\.pianoroll_palette"` | 0 (203/203) | governance-docs-ux.log | cd0a0812d1ef118b |
| old verdicts (Python, before switch) | `ctest -V -R ...` | 0 | old-ctest.log | f38d71eb4b12a5ee |
| parity (old vs new, 81 cases) | `python -I .autonomy/evidence/MG-845/parity_run.py <root> <build>/Release <Qt bin>` | 0 (all equal) | parity.md | 2f2fdfcd4c34feb3 |
| red test (one altered verdict) | `ctest -R ^governance\.r6_repo_check_batch_parity$ (record edited, then restored)` | 8 (failed as required) | red-batch-parity.log | afe249f07053c735 |
| ctest -N before | `ctest --preset windows-msvc-release -N` | 0 (1325) | ctest-names-before.txt | 7026cbfb963d5001 |
| ctest -N after switch | `ctest --preset windows-msvc-release -N` | 0 (1325) | ctest-names-after.txt | 0fb89a1b437940e5 |
| sorted name diff | `diff before after` | 0 (empty) | ctest-names.diff | e3b0c44298fc1c14 |
| count check | `ctest -N -R ... (unanchored / anchored)` | 0 (7 / 4) | count-check.log | 04ae7f90cd763528 |
| portability scan | `grep (see log)` | 0 | portability.log | e5d76c42b7bf69f1 |

Core Release build and tests: skipped (B6, gate covers). The full run count is 1327 because main added 2 tests after the switch; the switch itself left 1325 names unchanged.
Evidence scanned for personal paths: home directories replaced by <home>; parity.md uses <tmp>/<root>/<build>; the only Users path in parity.md is the synthetic leak fixture (C:\Users\someone).
