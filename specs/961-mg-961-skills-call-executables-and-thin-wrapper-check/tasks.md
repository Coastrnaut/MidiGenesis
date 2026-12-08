# Tasks: Skills and runbooks call the executables, and the thin-wrapper check (MG-961)

**Input**: specs/961-mg-961-skills-call-executables-and-thin-wrapper-check/ (spec, plan, research, data-model, contracts/skill-commands.md, quickstart)
**Prerequisites**: implement starts only after MG-950..MG-952, MG-956..MG-959 and MG-960 are reported done (op and run
contracts merged). Build and ctest only through the build token, `-j 8`, below normal; Release only.

## Phase 1: Setup

- [x] T001 Merge main; record the pre-MG-961 revision (last commit before the skill rewrite) in specs/961-mg-961-skills-call-executables-and-thin-wrapper-check/quickstart.md as the old side of the comparison
- [x] T002 Capture the old command lines of the four skills and seven runbooks at the T001 revision (`git show <rev>:<path>`) into tests/r6/operator/skills/old_commands.txt with the revision and each source file's sha256 in its header

## Phase 2: Foundational (checks first)

- [x] T003 [P] Write tests/governance/r7/thin_wrappers_retained.txt: `scripts/experiments/e[0-9][0-9]/*.py` (per-entry analysis), `scripts/experiments/theory_reference/` (independent reference), `scripts/experiments/citations.py` (owner Q5), `scripts/experiments/stats.py` (parity oracle until governance.r6_stats_parity covers every method), `scripts/experiments/studio.py#client (MG-752)..# END generated studio api` (generated client), `scripts/experiments/corpus.py#load_stored` (E48 residual, MG-940 W5), each with reason and end condition
- [x] T004 [P] Write tests/governance/r7/thin_wrappers/planted_wrapper.py.txt: a 10-line argument-parsing wrapper with one `hashlib.sha256(` line
- [x] T005 Write tests/governance/r7/thin_wrappers_test.cmake: scan `.py` files under scripts/experiments minus the retained set; categories hash, zip, schema, journal, transcript, render, canonical_write, freeze (research R3 patterns); print `retained` and `site <file>:<line> <category>` lines; MODE=report ends `r7_thin_wrappers: OK (report-only, N sites)`; MODE=enforce prints `FAIL ` per site; the planted wrapper always runs in enforce mode and must be caught, else no OK line
- [x] T006 Register `governance.r7_thin_wrappers` (`-DMODE=report`, TIMEOUT 300, LABELS governance, PASS `r7_thin_wrappers: OK`, FAIL `(^|\n)FAIL `) in tests/governance/CMakeLists.txt via the r7 foreach or a sibling add_test with MODE

## Phase 3: User Story 1 - skills reach the executables (P1)

**Goal**: every skill and runbook command line names mg_evidence; outcomes unchanged.
**Independent test**: dry paths old vs new equal (T013).

- [x] T007 [US1] Rewrite the command blocks of .claude/skills/r6-plan-experiment/SKILL.md and .claude/skills/r6-replay-verify/SKILL.md per plan.md command mapping (`<evidence>` placeholder defined in the text; no interpreter prefix, drift 2026-12-08) — done: both skills use `<evidence>/mg_evidence op ...`
- [x] T008 [US1] Rewrite .claude/skills/r6-new-experiment/SKILL.md steps 1, 5, 6, 7 (op new-experiment, op freeze, `mg_evidence run --entry docs/lab/experiments/<name>/prereg.md --bin <bin>`, op verify and replay); keep step 4's client import from studio.py — done: fenced block new-experiment, freeze, run --entry, verify/replay exp-<name>; client import kept
- [x] T009 [US1] Rewrite the command blocks of the seven runbooks in .claude/skills/r6-run-experiment/families/*.md and their expected-exit text against the MG-956..MG-958 contracts — done: seven runbooks on `<evidence>/mg_evidence op`
- [x] T010 [US1] Update .claude/skills/r6-run-experiment/SKILL.md (operator wording, stop rules unchanged) and its runbook sha256 table from the new LF bytes — done: operator wording, sha256 table refreshed
- [x] T011 [US1] Teach the embedded check in tests/r6/operator/skills/skills_common.cmake the `mg_evidence op <verb>` and `mg_evidence run` forms (verb and option tables from the MG-951/956..959 contracts; `mg_evidence --help --json` when built; a leftover studio.py op or run_experiment.py line is a finding); adapt the three planted cases in tests/r6/operator/skills/skills_commands.cmake to the new form without changing their count or meaning — done: OP/RUN forms and OLD_FORMS finding `old_form` in skills_common.cmake, planted `oldform` case

## Phase 4: User Story 2 - row O9 contracts (P1)

**Goal**: one planted case per exit code per command path, old and new equal.
**Independent test**: the O9 part of `governance.r7_skills_executables`.

- [x] T012 [US2] Write tests/r6/operator/skills/skills_executables.cmake: (a) dry paths of r6-plan-experiment and r6-run-experiment on the planted runner root's E93 (drift: E01 dry runs take about 4.5 min each) (fresh sessions, `--clock 2026-01-01T00:00:00Z`, never `--bin-root`), r6-replay-verify on the produced session, r6-new-experiment on a synthetic experiment in WORK, old text with studio.py and new text with mg_evidence, comparing plan table, plan_sha256, outcomes, chain head, replay outcome, first_mismatch and report runner outcome, files via `mg_evidence equiv compare`; (b) the O9 cases of contracts/skill-commands.md comparing exit, error code and output form; (c) one planted unknown-verb line that must fail in both; OK line `r7_skills_executables: OK` only when all match and the planted case failed — done: skills_executables.cmake (E93 runbook/plan/replay dry paths, r6-new-experiment, 39 O9 cases, planted unknown verb; replay_mismatch accepted on E93 runner sessions when old = new, finding in header)
- [x] T013 [US2] Register `governance.r7_skills_executables` in tests/r6/operator/skills/skills.cmake only `if(TARGET midigenesis_ws AND TARGET mg_evidence)` (TIMEOUT 900, LABELS governance, PASS `r7_skills_executables: OK`, FAIL `(^|\n)FAIL `, MG_EVIDENCE_PYTHON in ENVIRONMENT) — done: registered in skills.cmake; passed 14.5 s on the merged head
- [x] T014 [US2] Write the condition 10 key table (envelope `result`, `error.code`, plan_sha256, chain head, first_mismatch, outcome; class, emitter file:line, old default) and the condition 5 raise map (studio.py OpError sites on skill paths to mg_evidence exit and error code) into row O9 of docs/lab/engineering/rounds/round7/equivalence/orchestration.md — done: O9 condition 10 key table and condition 5 raise map (13 rows) in orchestration.md

## Phase 5: User Story 3 - thin-wrapper report (P1)

**Goal**: the remaining logic sites are listed.
**Independent test**: `governance.r7_thin_wrappers` output.

- [x] T015 [US3] Run the check through the build token; copy the site count per file into row O9's notes in docs/lab/engineering/rounds/round7/equivalence/orchestration.md as MG-963..MG-965's target list — done: report-only 246 sites in 7 files (corpus 8, evidence 86, freeze 12, run_experiment 53, studio 34, validity 53) in O9

## Phase 6: Polish

- [x] T016 Add the path-map proposals (skill command lines old to new; transcript `skills[].sha256` declared 5.3) to docs/lab/engineering/rounds/round7/equivalence/orchestration.md — done: two skill path-map rows; skills[].sha256 declared under rule 5.3
- [x] T017 Confirm `git diff main -- scripts/experiments docs/lab/paper/v2/deviation-log.md docs/lab/engineering/rounds/round6/claim-table-rules.md` is empty — done: empty against origin/main cfa92d174 (also docs/lab/paper/deviations.md and experiments-r6.md); 0 skill lines on studio.py op or run_experiment.py
- [x] T018 Build Release (agent-ninja-release) and run `ctest -R "^(governance\.r7_thin_wrappers|governance\.r7_skills_executables|governance\.r6_operator_skills_.*)$"` then the full Release ctest after the final `git merge main`, through the build token — done: Release build OK; targeted governance 296 (295 + r6_test_honesty fixed by honesty entries), docs 48/48, evidence.r7_*/cli.r6_operator_*/evidence.entries 58/58 on 7053ec8e8+

## Dependencies

- Phase 2 before 3-5. US1 before US2's dry paths (T012 needs the new text). US3 needs only Phase 2.

## Parallel examples

- T003 and T004 (different files). T007, T008 and T009 touch different files once T001 is done.

## Implementation strategy

- MVP: Phase 2 plus US3 (the report exists for group R), then US1 and US2 together.
