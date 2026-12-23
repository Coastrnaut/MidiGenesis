# Implementation Plan: Resume a planned campaign without replaying finished cells (MG-1322)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`kit run --resume` (tools/evidence/kit/run/run.cpp:140-440, MG-1043/1044/1764) already keeps every attempt with a
terminal line and records a started attempt without one as `failed` with `evidence.kit.interrupted` (run.cpp:195-219);
that cell is then terminal and never runs again. This feature adds an opt-in `--rerun-interrupted` (valid only with
`--resume`, modes offline_development, mock, replay; refused exit 7 `evidence.kit.rerun_not_allowed` for paid and
local_model before any write) that reruns each interrupted cell once as attempt 2 of the same attempt id, and a new
read-only `kit campaign-check --run-dir DIR` that checks one result per planned cell, no finished cell started again,
at most two attempts per cell, calls per attempt within the operation's `maxCalls`, output sizes within
`maxOutputBytes`, and a zero plan budget in no-send modes. Without the option `kit run` is byte-for-byte the old route.

**Operator only (never an agent)**: paid or local-model campaigns and any decision about a cell whose request may have
reached a provider (MG-341 rule: never resent automatically). **Agent-doable (this plan)**: the no-send rerun, the
check, and mock-only tests.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_evidence_lib kit run (tools/evidence/kit/run/run.cpp, run.h, report.cpp:167 `runCommands()`),
operation registry (tools/evidence/kit/ops/registry.h: `Operation::maxCalls` :79, `maxOutputBytes` :75;
`mock_reply/1` registry.cpp:36), the pause hook (`runall::installPauseHook`, tools/evidence/journal.h; kill points
`artifact:`, `index:`, `terminal:` per ok attempt, run.cpp:396-406)
**Storage**: the run folder as today (plan.json, attempts.jsonl, artifacts/, index.csv, work/); new journal fields
`attempt` (integer, absent = 1) and `rerun_of` (journal line number of the interrupted line) on rerun lines only
**Testing**: CMake script tests in tests/evidence/campaign/campaign.cmake (MODE resume, seeds, caps, restart, prepare) registered in
tests/evidence/CMakeLists.txt as `backlog.cap_0036.ac01_resume_without_replay`, `backlog.cap_0036.ac02_campaign_caps`,
`backlog.cap_0036.ac03_planted_full_restart` (LABELS evidence, PASS_REGULAR_EXPRESSION "campaign: OK") and, by exit
status only, `evidence.campaign_seeds` and `evidence.campaign_rerun_prepare`; existing
`evidence.r8_kit_ops_cancel` and the other `evidence.r8_kit_ops_*` / `evidence.r8_kit_rec_*` unchanged
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: research tool (Qt-free CLI)
**Performance Goals**: the 12-cell mock campaign and its resume each finish in under 10 s
**Constraints**: Qt-free, network-free; mock transport only (spy `real_sends` 0); no change to paid/local_model
behaviour except the new refusal of the option
**Scale/Scope**: about 80 lines in run.cpp, about 220 lines in a new campaign.cpp, one test script, one definition fixture

## Constitution Check

- I/II Qt-free, offline: kit code is Qt-free; tests use mock transport only. PASS
- III Safe optional integrations: no automatic resend in any mode that can send; the option is refused there. PASS
- Studio 2.0 no-resend rule (MG-341): kept; only zero-budget modes rerun. PASS
- V Proportionate verification: three focused tests plus the unchanged MG-1043/1044 kit tests as regression. PASS
- Old route: without the option the journal and result are unchanged (`evidence.r8_kit_ops_cancel` asserts one terminal
  line per attempt and still passes). PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1322-mg-1322-privacy-provider-experiment-runner-mg-evidence-operator-crea/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/campaign.md
└── checklists/requirements.md, checklists/campaign-resume.md
```

### Source Code (repository root)

```text
tools/evidence/kit/run/run.cpp        # --rerun-interrupted flag, mode refusal, rerun loop, attempt/rerun_of fields,
                                      # attempt-2 artifact name <id>-a2-<name>
tools/evidence/kit/run/campaign.cpp   # campaignCheckCommand(): read run folder, rules C1..C8, report
tools/evidence/kit/run/run.h          # Command campaignCheckCommand();  // MG-1322
tools/evidence/kit/run/report.cpp     # runCommands() gains campaignCheckCommand()
tools/evidence/CMakeLists.txt         # kit/run/campaign.cpp (shared list, append only)
tests/evidence/campaign/campaign.cmake            # MODE resume | seeds | caps | restart | prepare
tests/evidence/campaign/mock-campaign.json        # definition: arms reply (mock_reply/1) and tune (regen_basic/1),
                                                  # mode mock, seeds [1,2]
tests/evidence/CMakeLists.txt                     # five add_test rows
tests/governance/gate_core_step/core-step-dropped-tests.tsv, tests/r6/end_user_paths/honesty-reasons.json
```

**Structure Decision**: extend `kit run`, add one kit command; no new library.

**Shared with**: sibling experiment-runner ids MG-1323/1324/1326/1341/1350/1351/1352 add commands to
tools/evidence/commands.cpp or kit lists, sources to tools/evidence/CMakeLists.txt and tests to
tests/evidence/CMakeLists.txt (append-only lines). This feature owns `tools/evidence/kit/run/campaign.cpp`, the
`--rerun-interrupted` code in kit/run/run.cpp and `tests/evidence/campaign/`. MG-1326 (job and provider timing) may add
fields to the same kit run journal lines: both features only add fields, never rename one; whichever lands second
merges in run.cpp's line building. No sibling plans a function or test named here (MG-1350 `cap-prefix`, MG-1324
`record-scan`).

## Splits

None (no GUI part).

## Complexity Tracking

None.

## Update of 23 December 2026 (independent reader's findings)

- Two seeds: the definition has seeds [1, 2] and the arms `reply` and `tune`, so 12 cells (research R7). `evidence.campaign_seeds`
  compares every resumed output with an uninterrupted run's, after a stop at seed 1 and after one at seed 2.
- Rule C7 has a test: a plan with a budget and a right hash (research R8).
- run.cpp: a failed preparation of a rerun cell is written as its second attempt and the cell leaves the rerun list; an
  interrupted line followed by the cell's own finish line no longer makes it eligible (research R9).
- campaign.cpp: rule C3 counts a start after any finish line but the interrupted record.
- These changes and tests were first built and run on 23 December 2026: see "Results of the second version" at the end. The results below are those of commit c6098c076c, with one
  seed and 6 cells; they do not cover this update. New tests need a new configure.

## Results

Slot 2 (feat/r7-g011-privacy), 23 December 2026, Release build of mg_evidence.

- `backlog.cap_0036.ac01_resume_without_replay`, `ac02_campaign_caps` and `ac03_planted_full_restart` pass
  (commit c6098c076c; 102.6 s, 23.1 s and 21.5 s; each kill waits for its 20 s timeout).
- The campaign definition has two `mock_reply` arms over three briefs and one seed, not one arm and two seeds:
  `kit plan` needs 2 to 16 arms. It is still 6 cells.
- SC-001: after the kill at cell 2's artifact write and the resume with the option, 6 of 6 cells have one output and
  6 index rows; cell 1 started once; cell 2's attempt 2 is ok, names its interrupted line and its `-a2-` output.
- SC-002: the mock calls on the finish lines equal those of an uninterrupted run of the same plan.
- SC-003: the planted full restart fails `replayed` and `extra_output` for all 6 cells and leaves every file
  unchanged; the planted attempts, calls and output-size copies fail their code naming cell 1; a budget edited
  into plan.json is malformed (exit 3); an environment-mismatch run fails `no_result` for all 6 cells.
- SC-004: a resume without the option keeps cell 2 failed with 5 outputs. All 56 `evidence.r8_kit*` tests pass
  unchanged, `evidence.r8_kit_ops_cancel` included.
- The check and the option have no red run against an older binary: the planted copies above are the faults the
  check must catch, and the old route is the run without the option.
- `mg_repo_check cmake-script-policy`: OK (610 scripts). The interface index check reports no row for
  `mg.kit.campaign_check/1` (its one defect, `mg.model_support/1`, is another feature's), so it was not regenerated.

### Results of the second version (fix/g011-reader-faults, 5c415df0ad)

A scratch worktree, 23 December 2026, Release build of mg_evidence and the helper programs the tests start.

- `backlog.cap_0036.ac01` to `ac03`, `evidence.campaign_seeds`, `evidence.campaign_rerun_prepare` and every `evidence.r8_kit_*` test pass.
  Of the 76 tests run for this feature and MG-1324, 74 pass. `governance.interface_index` and `governance.r6_test_honesty` fail
  because the programs they start or look for were not built here; they run in the batch gate.
- Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/g011, listed in INDEX.txt there: test-5c415df0ad.log, plants/plant-1322-<name>.test.log, and
  first-version-1322-test.log for the first version. The full build log of 70f1795ae4 is gone (written over), and no log
  of the first version's run of the 56 `evidence.r8_kit*` tests was found; the runs above include those tests.
- Planted faults, one at a time, each against the 5 tests of this feature (patches: C:/GIT/MidiGenesis-tmp/spec-handover):

| Planted fault | Red tests |
|---------------|-----------|
| no-budget-rule | `backlog.cap_0036.ac02_campaign_caps` |
| only-after-ok | `backlog.cap_0036.ac02_campaign_caps` |
| prepare-started | `evidence.campaign_rerun_prepare` |
| seed-mix | `evidence.campaign_seeds` |
