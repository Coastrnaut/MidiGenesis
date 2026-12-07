# Feature Specification: `studio lab lock-cases` and `studio auto log --trace` (E06/E60 case sets, E29 trace)

**Feature Branch**: `feat/mg-920-923-analysis-outputs` (spec directory `922-mg-922-studio-lab-lock-cases`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-922, Round 7 group G4 (analysis outputs), engineering amendment `round7pre1206` (owner direction
2026-12-06: execute all of Round 7 before the freeze). New `studio lab lock-cases` returning the frozen case set and
cases_sha256, replacing scripts/experiments/e06 and e60 `make_cases`; and `studio auto log --trace` (evaluations with
best so far, share and the stop rule fired, anytime AUC), replacing the e29 trace building; the E29 seed-sensitivity
census and the by_construction labels of the E29 pre-run row are reported by the command, not computed in Python.
Acceptance (round7-plan.md G4): the e60 cases.json agrees with make_cases (and the e06 one); a constant curve is
reported as e29 reports it; `core.r7_lock_cases`, `cli.r7_lock_cases`, `core.r7_auto_trace` and `cli.r7_auto_trace`
pass.

## Clarifications

### Session 2026-12-07

Autonomous run (CLAUDE.md: never stop to ask); each answer is the documented default, a reversible lead decision.

- Q: The inventory row sketches `--input SONG --seed S --classes ...` with per-case lock geometry; what does this feature return? -> A: The frozen case sets exactly as e06 and e60 `make_cases()` return them (`--mode e06|e60`), the part that is byte-checkable against the committed cases.json files. Per-song lock windows, targets and changes stay in the E06/E60 migrations (MG-931, MG-947), which read the song through existing studio commands (FR-001, Assumptions).
- Q: How is cases_sha256 defined? -> A: sha256 of the canonical compact dump of the case document (sorted keys, no spaces, shortest round-trip numbers), which equals Python's `json.dumps(cases, sort_keys=True, separators=(",", ":"))` for these ASCII documents (FR-002).
- Q: Which stop rule does the trace mark? -> A: E29's rule D (`stop_index(trace, ("D",))`): stop at the first full share, else when the share gained over the last 2 evaluations is at most 0.01, else at evaluation min(8, n) (FR-005).
- Q: How is the seed-sensitivity census computed for one brief? -> A: Over this run and the runs named by `--census-runs`: the distinct single-pass shares (a null note share counts 0.0, as e29 `share`), seed_sensitive when more than one; the caller sums briefs into E29's k (FR-006).
- Q: What does by_construction mean in the output? -> A: Two E29 labels: plan_ok_at_first (the plan-level fields met at the first evaluation, E29 `plan_level`) and, in the census, each other run's label against this run: by_construction when the evaluated revision sequences are equal, contrast otherwise (E29 `failed_constraint_cases`) (FR-005, FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The frozen E06 and E60 case sets from the CLI (Priority: P1)

The E06 and E60 step lists (after migrations MG-931 and MG-947) call `studio lab lock-cases --mode e06|e60` to obtain
the frozen case set and its sha256 instead of drawing it with Python's `random` in make_cases().

**Why this priority**: both experiments refuse to run (not_estimable) when cases.json differs from make_cases(); the
migrations need the case set from C++ first.

**Independent Test**: Compare the command's case document with the committed cases.json and with the unchanged
make_cases().

**Acceptance Scenarios**:

1. **Given** `--mode e06`, **When** the command runs, **Then** `cases` equals scripts/experiments/e06/cases.json and
   e06 make_cases() (990 cases, ids E06-0001..E06-0990), with count 990 and a 64-hex cases_sha256.
2. **Given** `--mode e60`, **Then** `cases` equals scripts/experiments/e60/cases.json and e60 make_cases() (120 cases,
   main-01#01..main-22#15).
3. **Given** the same call twice or on either host, **Then** the results are identical.

---

### User Story 2 - The E29 trace of an autonomous run (Priority: P1)

The E29 step list (after migration MG-933) calls `studio auto log --project P --run N --trace` and reads the
evaluations, the best-so-far trace, the anytime AUC, the first full evaluation and the evaluation where stop rule D
fires, instead of rebuilding them in Python from the decision records.

**Why this priority**: E29's primary (anytime AUC, L minus O) and its stop-rule secondaries are built from the trace.

**Independent Test**: Run e29 `summary`, `best_trace`, `share`, `auc`, `first_full` and `stop_index` on the real
`auto log` output of offline runs on a development plan and compare with the command's trace.

**Acceptance Scenarios**:

1. **Given** an offline run, **When** `auto log --trace` runs, **Then** `trace.evaluations` are the log's check steps
   with an evaluation (same order and revisions), each with note_share, note_failed, failed, plan_ok, objective and
   guard_flagged as e29 `summary` computes them; `trace.trace` has budget entries (default 12) of best_so_far
   revision, share and stop_rule_fired; anytime_auc, first_full and stop_at equal e29.
2. **Given** a run whose curve is constant (the share never changes), **Then** the trace keeps that share at every
   evaluation, anytime_auc equals it, first_full is null unless it is 1.0, and stop rule D fires at evaluation 3 (as
   e29 reports it).
3. **Given** `--census-runs 2,3`, **Then** `census` lists the three runs with their labels, the distinct shares and
   seed_sensitive.
4. **Given** `auto log` without `--trace`, **Then** the output is unchanged (no trace, no census).

---

### User Story 3 - Refusals (Priority: P2)

1. **Given** `lab lock-cases` without `--mode` or with a mode other than e06 and e60, **Then** exit 2 (`studio.usage.mode`).
2. **Given** `--trace-budget` outside 1..64 or `--trace-budget`/`--census-runs` without `--trace`, **Then** exit 2
   (`studio.usage.trace_budget`, `studio.usage.trace`).
3. **Given** a `--census-runs` list that is not 1 to 64 run numbers, **Then** exit 2 (`studio.usage.census_runs`); a run
   number with no run, exit 5 (`orch.auto.run_unknown`).

### Edge Cases

- A run with no evaluation: trace empty, anytime_auc, first_full, stop_at and plan_ok_at_first null.
- Fewer evaluations than the budget: the trace is padded with the last best (e29 `best_trace`).
- A later evaluation with a higher share but a lower objective (satisfied_hard, then -failed_distance): it is not the
  best so far.
- Ties in the objective keep the first best.
- A run with no brief.key or chord_fit check: note_share null, its share 0.0.
- midigenesis_studio_core has no persistent project store: `auto log` (with or without `--trace`) is refused there
  with exit 7 (`studio.host.no_persistent_store`), the existing behaviour of every `--project` command.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio lab lock-cases --mode e06|e60` MUST return `cases` equal to the respective make_cases() document
  (schema, seed 20261203, sizes or classes, cases with every field) drawn with an exact port of CPython 3.12
  random.Random (string seed version 2, getrandbits, randrange by rejection, shuffle).
- **FR-002**: The result MUST carry schema mg.lock_cases/1, mode, source (the make_cases it replaces), count and
  cases_sha256 (sha256 of the canonical compact dump of `cases`).
- **FR-003**: `lab lock-cases` MUST be registered for both studio hosts with the mg.studio.cli/1 envelope, exit codes
  (0, 1, 2), a closed parameter schema (mode checked by the command, so both refusals give `studio.usage.mode`), an output schema, side effect `read`, base revision `none` and
  catalog examples.
- **FR-004**: `studio auto log` MUST accept `--trace`, `--trace-budget N` (1..64, default 12) and `--census-runs
  N1,N2,...` and add `trace` (and `census`) to its result without changing the existing fields.
- **FR-005**: `trace` (schema mg.auto_trace/1) MUST hold budget, evaluations (revision, note_share, note_failed,
  failed, plan_ok, objective [satisfied_hard, -failed_distance], guard_flagged), trace (i, best_so_far, share,
  stop_rule_fired), anytime_auc (plain left-to-right mean of the shares; null with no evaluation), first_full, stop_rule,
  stop_at and by_construction {plan_ok_at_first}, equal to e29 summary, best_trace, share, auc, first_full,
  stop_index(("D",)) and plan_level.
- **FR-006**: `census` MUST hold runs (run, evaluations, label: null for this run, by_construction or contrast for the
  others), distinct_shares (sorted) and seed_sensitive, as E29 computes its per-brief census values in `finish` and the
  label in `failed_constraint_cases`.
- **FR-007**: The command catalog, action audit and studio client wrapper MUST be regenerated by their generators.
- **FR-008**: Results MUST be canonical JSON with no clock, host or absolute path; both commands MUST be offline;
  `lab lock-cases` reads no file and `auto log` writes nothing.
- **FR-009**: The logic MUST live in the Qt-free core (src/analysis/lock_cases.cpp, src/analysis/auto_trace.cpp).
- **FR-010**: Tests MUST use development inputs only (tests/fixtures/mgl/genres/pop.mgl, hand-built records, the
  committed cases.json files), never an R6-004 song or brief, a registered input, out/r6-holdout or its backup.
- **FR-011**: Equivalence with e06/e60 make_cases and e29 MUST be shown on development (D) and synthetic (S) inputs in
  the feature's equivalence log.
- **FR-012**: Real-shaped inputs (equivalence-checklist condition 9): every field the trace reads from `auto log`
  output MUST be checked present in real output of an offline run on a development plan.
- **FR-013**: scripts/experiments/e06, e60 and e29 MUST stay unchanged in this feature.

### Key Entities

- **Case set**: the frozen make_cases() document of one experiment.
- **Trace**: one run's evaluations and best-so-far curve with its summary values.
- **Census**: the seed-sensitivity summary over runs of one brief.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both case sets equal their cases.json and make_cases() (100% of 1110 cases).
- **SC-002**: On 3 offline runs of a development plan, every pinned trace value (note shares, shares, anytime AUC,
  first_full, stop_at, plan_ok_at_first) and the census equal e29 (identical).
- **SC-003**: The hand-built constant curve gives auc = its share, stop_at 3, first_full null.
- **SC-004**: Each refusal of User Story 3 gives its documented exit.
- **SC-005**: `ctest -R "^(core|cli)\.r7_(lock_cases|auto_trace)$"` passes.

## Assumptions

- The per-song lock geometry of E06 (lock window, concurrent target, changes) and the E60 note choice read the song
  snapshot and stay with the E06/E60 migrations; this feature fixes the seeded draws they depend on.
- Offline runs on the development plan are deterministic for a fixed seed and clock (the oracle pins values, not
  revision hashes).
- Predecessor MG-752 is passed.
