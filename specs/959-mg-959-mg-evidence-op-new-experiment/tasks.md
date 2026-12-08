# Tasks: `mg_evidence op new-experiment/freeze` (MG-959)

**Input**: Design documents from `specs/959-mg-959-mg-evidence-op-new-experiment/` (spec.md, plan.md, research.md, data-model.md, contracts/op-experiment-cli.md, quickstart.md)

**Tests**: requested by the spec (FR-006, FR-007): harness case `new-experiment` in tests/r6/r7/op_check.py and CTest `evidence.r7_op_new_experiment`.

**Split note** (lead decision 2026-12-07, round7-plan.md section 11.1, cycle-time rule 7): T010-T014 (the reproducibility lint scanner) are plan sub-id MG-959b and are done by a later agent; they stay unchecked here. MG-959 passes only on a gate that holds both parts.

## Phase 1: Setup

- [x] T001 Add tools/evidence/op_experiment.cpp and tools/evidence/op_lint.h to the mg_evidence target in tools/evidence/CMakeLists.txt and the new-experiment/freeze verbs to the verb table in tools/evidence/op_verbs.cpp

## Phase 2: Foundational

- [x] T002 Declare the lint seam `lintExperiment(folder, root, listedFixtures) -> mg::Json` (array of {rule, file, line}) in tools/evidence/op_lint.h, returning an empty array until MG-959b
- [x] T003 Implement `experiment_dir` in tools/evidence/op_experiment.cpp: options {root: value}, exactly one positional matching `[a-z0-9][a-z0-9-]{0,63}` else exit 7 op.scaffold.name with "op <verb> takes one name of letters a-z, digits and '-'"; root = `--root` or the repository; folder = root/docs/lab/experiments/NAME

## Phase 3: User Story 1 - Scaffold a new offline experiment (P1) MVP

**Goal**: the scaffold files are byte-identical to studio.py's.
**Independent Test**: the same name scaffolded by both tools into two synthetic roots; files and documents equal.

- [x] T004 [US1] Implement `op new-experiment` in tools/evidence/op_experiment.cpp: refuse an existing folder (op.scaffold.name, "experiment NAME exists; nothing was written"); create results/; prereg.md (title, blank, instruction line, blank, then `- **Field**: ` for the 23 PREREG_FIELDS), run.py (RUN_TEMPLATE with the name), fixtures.json (`{"fixtures": []}` indented 2, final newline), all through the text-mode writer; print {name, folder relative posix, files [prereg.md, run.py, fixtures.json, results/], fields 23}
- [x] T005 [US1] Add the scaffold cases (valid name, existing name, bad name, no name, unknown option) to the `new-experiment` case of tests/r6/r7/op_check.py, byte-comparing every written file

## Phase 4: User Story 2 - Freeze a filled preregistration (P1)

**Goal**: freeze refusals and the lock equal studio.py's.
**Independent Test**: planted defects give equal exit, code, message and no lock; a valid draft gives a byte-identical lock; add-only holds.

- [x] T006 [US2] Implement `op freeze` in tools/evidence/op_experiment.cpp in studio.py order: no prereg.md = io exit 3 op.io.no_experiment "no experiment NAME"; lock exists = op.freeze.frozen; fields by the `- **Field**: value` line rule (trimmed, last wins), first empty PREREG_FIELD = op.freeze.field_missing "field F: empty or missing"; Cost class not offline = op.freeze.cost_not_offline; fixtures (path relative to root; no `path` = op.internal) whose file is missing or sha256 differs = op.freeze.fixture_hash
- [x] T007 [US2] Write prereg.lock.json in tools/evidence/op_experiment.cpp (schema mg.r6.experiment.lock/1, name, prereg_sha256, run_sha256, fixtures_sha256, lint from the seam; indent 2, sorted keys, final newline, text mode) and print the lock
- [x] T008 [US2] Add the freeze cases (empty field, paid cost class, changed fixture byte, missing fixture, missing experiment, second freeze, valid draft with one listed fixture, add-only second experiment) and a planted failing case (a different expected lock must fail the harness) to tests/r6/r7/op_check.py
- [x] T009 [US2] Register CTest `evidence.r7_op_new_experiment` in tests/evidence/CMakeLists.txt (Python3 only; no studio host needed; PASS_REGULAR_EXPRESSION `r7_op_new_experiment: OK`)

## Phase 5: MG-959b - Reproducibility lint scanner (split off, not in this agent's scope)

- [x] T010 MG-959b: Python tokenizer for run.py and the imported experiment modules in tools/evidence/op_lint.cpp — done: Tokenizer in op_lint.cpp (strings with prefixes/triple quotes/escapes, f-string fields, comments, continuations, logical newlines)
- [x] T011 MG-959b: shape helpers (imports, calls, attribute chains) in tools/evidence/op_lint.cpp — done: ShapeReader (imports, calls with studio.py's dotted name and positional args, for/comprehension iterables)
- [x] T012 MG-959b: the five lint rules (unseeded random, wall clock, unlisted reads, network modules, set-order output) in tools/evidence/op_lint.cpp — done: lintSource, the five rules as lint_file
- [x] T013 MG-959b: the repository domain (listed fixtures, paths relative to the root) in tools/evidence/op_lint.cpp — done: lintListed/relativeTo (root-relative listed fixtures, case-insensitive on Windows), amendment 001
- [x] T014 MG-959b: the lint and repository-domain cases (equal findings with studio.py on planted drafts) in tests/r6/r7/op_check.py — done: lintdemo drafts (run.py, helper.py, seeded.py; with and without the listed fixture) in op_check.py; locks byte-equal with studio.py, all five rules found; evidence.r7_op_new_experiment passes

## Phase 6: User Story 3 - The skill calls the executable (P2)

- [x] T015 [US3] Edit .claude/skills/r6-new-experiment/SKILL.md steps 1 and 5 to call `build/windows-msvc/Release/mg_evidence.exe op new-experiment <name>` and `... op freeze <name>` (studio.py named as the equivalent oracle until MG-963b), and keep the r6-run-experiment families table hashes valid
- [x] T016 [US3] Run `ctest -R "^governance\.r6_operator_skills_"` to confirm the skills checks still pass

## Phase 7: Polish

- [x] T017 Confirm no write to the registration (frozen.json, multiplicity_registry.json, experiments-r6.md) and `python -I scripts/experiments/freeze.py --check` says frozen: OK
- [x] T018 Build through the build token and run `ctest -R "^evidence\.r7_op_new_experiment$"` through the test token
- [x] T019 Re-tick polish verification after the final `git merge main` and the targeted tests (a), (b), (c)

## Dependencies

- MG-956 dispatcher first; T002-T003 before the stories; US2 uses US1's scaffold; MG-959b (T010-T014) replaces the seam body only.

## Parallel Examples

- T005/T008 (harness) in parallel with T004/T006/T007; T015 independent of the C++.

## Implementation Strategy

MVP: scaffold (US1); then freeze with the empty seam (US2); then the skill (US3). MG-959b fills the seam later.

## Phase 8: Convergence

- [x] T020 Remove the stale "Until the lint scanner (MG-959b) is merged the executable records an empty lint list" sentence from step 5 of .claude/skills/r6-new-experiment/SKILL.md now that op_lint.cpp fills the seam, and rerun `ctest -R "^governance\.r6_operator_skills_"` per FR-004, FR-005 (partial) — done: sentence removed; governance.r6_operator_skills_commands/lint/cover pass
- [x] T021 Update the header comment of tools/evidence/op_experiment.cpp, which still calls the lint a seam MG-959b will fill, per FR-004 (partial) — done: header names op_lint.h/op_lint.cpp
