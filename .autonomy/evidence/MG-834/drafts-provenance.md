# MG-834 (R6-258) drafts and provenance: evidence

Revision tested: 15d216cf49588f445daf53881567e6a89ceabef4 (feat/mg-834-drafts-provenance with main merged at that commit). Offline, 0 USD, no provider calls.

| Check | Command | Exit | Result | Log | sha256 |
|---|---|---|---|---|---|
| Count check | `ctest --preset windows-msvc-release -N -R "^(gui\.r6_promote_merges_main_edits\|core\.r6_approval_provenance\|cli\.r6_compose_rounds_run)"` | 0 | Total Tests: 3 | - | - |
| Named tests | `R6RX='^^(gui\.r6_promote_merges_main_edits^\|core\.r6_approval_provenance^\|cli\.r6_compose_rounds_run)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 ...'` | 0 | 3/3 passed | named-tests.log | b02e7d07d512b09ece955d10e1fb5ad36ba8d95edef4b323ebbf389161c9530f |
| Full Release ctest | `cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -j 8 --output-on-failure'` | 0 | 1311/1311 passed (no timeout reruns needed) | full-release-ctest.log | 6153d242f82832cfc7b6e792d5e9e7699adc0b2c3ff74e3f0622f0d40602bbc8 |
| Core Release build/tests | windows-msvc-core* presets | - | skipped (B6, gate covers) | - | - |

Before the fix (before-fix.log, before-fix-gui.txt): gui failed keepsMainEditAfterFork, conflictRefused and confirmationText;
cli reported review jobs 0, merged 0, stop no_candidate. After: compose --rounds 2 --seed 7 gives review jobs 2, merged 2, draft
critique/study-review/r2-8, stop max_rounds, rounds_run 2; compose --rounds 3 --preset pop --seed 1 still stops at no_candidate
with detail "orch.revision.infeasible: ... (64 findings left)" (genuine: no variant reduced a finding; reported, not silent).
