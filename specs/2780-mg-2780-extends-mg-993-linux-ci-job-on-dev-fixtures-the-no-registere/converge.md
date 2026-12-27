# Outside converge: MG-2780

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome converged (gaps 0)

The feature is a repository governance check of `.github/workflows/` (CI process); it has no CLI, MCP or studio entry
point by design, so column (a) is "n/a (process only)" with the check script as the evidence file.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | n/a (process only). tests/governance/CMakeLists.txt:850-856 runs tests/governance/portability/ci_workflow_separation_test.cmake with PART=ac01; rule in `_judge` :108-147 (file present :110, name :117, runs-on missing/expression :124, calls :126, build job on non-macos- :129, no build job :138); reader `_read` :36-104 skips comments :46 | backlog.r8_507.ac01; governance,tier_gate; Passed | `backlog.r8_507.ac01: OK (macos-ci build jobs on macOS runners: ...; control jobs: ..., 4 planted refused)` :254; PASS_REGULAR_EXPRESSION CMakeLists.txt:855 checks it | no |
| FR-002 | n/a (process only). Same script PART=ac03, `_judge` :149-181 (name = stem :153, unique :157, macos- preset :162, macos- runner :167, windows-ci/linux-ci present :178) | backlog.r8_507.ac03; governance,tier_gate; Passed | `... OK (<n> workflows named by file: ...; no macOS runner or preset outside macos-ci, 3 planted refused)` :182,254; checked by :855 | no |
| FR-003 | n/a (process only). Plantings built at run time under WORK :195-232 (ac01: 4 incl. MG-993 passed state :219; ac03: 3 incl. MG-993 passed shape :227); accepted plant fails :236-247 | backlog.r8_507.ac01, backlog.r8_507.ac03; governance,tier_gate; Passed | `FAIL acNN: planted '<label>' was accepted` :244; PASS pattern requires `[34] planted refused` :855 | no |
| FR-004 | n/a (process only). OK line :254; refusal `FAIL ${PART}: ${_reason}` :251 with reasons formed `<file>[ job <job>]: <reason>` :111-136, :154-168 | both tests; Passed | OK text checked by :855; FAIL prefix by FAIL_REGULAR_EXPRESSION :856; real-folder refusal text not exercised (real folder passes) | no |
| FR-005 | n/a (process only). Evidence: registration CMakeLists.txt:847-857, honesty-reasons.json:122, core-step-dropped-tests.tsv:827-828; .github/workflows still has names linux-ci/macos-ci/windows-ci (:16/:1/:9) | governance.r6_test_honesty and governance.gate_core_step_dropped_list (side rows present) | none user-visible | no |
| FR-006 | n/a (process only). Script line 1 `cmake_minimum_required(VERSION 3.25)`; plain-text reading :26-33; no file(DOWNLOAD) | both tests; Passed | none | no |
| SC-001 | n/a (process only) | backlog.r8_507.ac01 and .ac03; governance,tier_gate; Passed at fc642405e1 | OK lines; checked | no |
| SC-002 | n/a (process only). 4 ac01 plants :218-224, 3 ac03 plants :226-232 | both tests; Passed | `4 planted refused` / `3 planted refused` (pattern `[34]`) | no |
| SC-003 | n/a (process only). Evidence: tasks.md T008; script writes only under WORK :193-194 | none (process claim) | none | no |

## Gaps

None in the specified scope (AC-1, AC-3).

Record note (not a code gap): AC-2 and AC-4 are out of scope per spec Scope and were split to MG-3891 (ledger note,
2026-12-22), but MG-2780's ledger acceptance still lists AC-2 and AC-4 (tests backlog.r8_507.ac02/.ac04, not
registered); the ledger note says the acceptance must be amended before MG-2780 is recorded.

Minor observation: a matrix list label such as `[macos-26, ubuntu-latest]` is not treated as UNREADABLE (only `$`
expressions are); no such label exists today, and in ac01 a build job with it would still be refused (does not start
with `macos-`).

## Group 9 build, 2026-12-24 (first look by the building agent, branch feat/group-9-build-tests-docs)

No code change. `backlog.r8_507.ac01` and `backlog.r8_507.ac03` (labels `governance,tier_gate`) passed on 2026-12-24 in
slot-2b (group-logs/g9/test-2.log). Plant: spec-handover/planted-MG-2780-name-not-checked.patch (the top-level name of
macos-ci.yml is not compared, so the planted `name: mac` is accepted); red log in spec-handover/MG-2780-plants-run-2026-12-24/.
Owner item, unchanged: AC-2 and AC-4 moved to MG-3891; the ledger acceptance must be amended before this is recorded.

```
PATH      command: cmake -DROOT=<repo> -DWORK=<dir> -DPART=ac01 -P tests/governance/portability/ci_workflow_separation_test.cmake
INPUT     .github/workflows of the checkout; 4 (ac01) and 3 (ac03) planted copies
SEES      "... OK (<n> workflows named by file ...; 4 planted refused)"
STORED    planted copies under the build folder only
KILL      n/a
NOT       macos-ci.yml removed, renamed or with a job on ubuntu-latest: "FAIL ac01: planted '<label>' was accepted" never shows
TEST      backlog.r8_507.ac01, backlog.r8_507.ac03 (gate tier)
```
