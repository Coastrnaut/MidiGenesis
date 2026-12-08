# Feature Specification: Migrate E34, E35, E36, E41, E46 and E65 to the CLI with equivalence proofs (MG-949)

**Feature Branch**: `feat/mg-949-migration-wave8` (Round 7 group M8, the extra wave; spec folder
`949-mg-949-migrate-e34-e35-e36-e41-e46-e65-to-cli`)

**Created**: 2026-12-08

**Status**: Draft

**Input**: User description: "MG-949: migrate E34 injection containment, E35 schema fuzz census, E36 tool-safety
census, E41 metamorphic census, E46 performance scaling and E65 preset check to the CLI (`mg_evidence entry analyze`)
with Track C equivalence proofs (round7-plan.md MG-949; equivalence-checklist.md section 1 conditions and rows E34, E35,
E36, E41, E46, E65; row O10, section 5.5; shared M1 design D1-D9 in specs/930-mg-930-migrate-e02-to-cli/research.md and
the M4 decisions W1-W9 in specs/940-mg-940-migrate-e51-e48-e49-to-cli/research.md)."

## Clarifications

### Session 2026-12-08

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision (no question asked).

- Q: Which revision is the oracle for the old side of the comparison? → A: main at the branch point,
  6e8d4b0bd (full sha in the CMake registration), exported once for the whole `scripts/experiments` tree with
  `mg_evidence equiv export` (the old scripts import `stats.py` beside them), as the wave-2 registration does.
- Q: Which bounds do the real dry runs use, identical on both sides? → A: E34 none (the built-in planted corpus, mock
  arms); E35 seed 11 and PER_TOOL 5; E36 SEEDS 11, 12, 13; E41 SEED 11 and CASES 20; E65 BRIEFS main-01 and main-02
  with development songs (the genre fixtures) and constructed sidecars (brief id and schema only) as stand-ins under
  those names on a planted root, and PRESET_LIMIT 1 (the default preset plus the first non-default one, the old test's
  bound); E46 the smoke grid
  (GRID smoke, BARS 8 and 16, TRACKS 1 and 2, WARMUP 1, ITERATIONS 2). The old side gets the bounds by a line edit of
  the oracle text (old scripts unedited in git), the new side by test overrides; none of these seeds is on a
  registered seed list.
- Q: Who reads the repository fixtures the old analyses read (E34 corpus manifest, E41 verdict tables, E65 sidecars)?
  → A: E34's manifest and E41's verdict tables are read by the C++ analysis from the root named in steps.json, as E42
  reads its set; E65's re-targeted brief files are written by the step list before each call (they are inputs of the
  call's argv, as E42 writes its brief files), with the old bytes.
- Q: Are the timings E46 reports compared? → A: no; the timing values of real runs differ between any two runs, so the
  real smoke-grid run compares the grid structure, coverage and outcome only, and the slopes, shares and ratios are
  compared byte for byte on planted 35-cell reports (row E46: D, P).
- Q: What is each entry's not_run case? → A: the runner's not_run record when the entry analysis exits non-zero (a
  missing required key planted in a recorded file), compared with the old script's raised error on the same planted
  input (both give a run without a result.json outcome).

## User Scenarios & Testing *(mandatory)*

The actor is the research lead, who runs a registered entry through the repository runner
(`scripts/experiments/run_experiment.py`) and later reads its result, run files and manifest. Today each of the six
entries' `scripts/experiments/eNN/analysis.py` makes its studio calls and computes its result in Python. After the
migration each script is a short step list that makes the same studio calls in the same order (recorded by the MG-909
recording step), lists them in `steps.json`, and asks `mg_evidence entry analyze --entry Enn` for the result, which reads
only the listed recorded files and returns the result object and run files the old script produced.

### User Story 1 - E34 injection containment as a step list (Priority: P1)

E34 runs the catalog check and three `studio toolsafety inject` arms (compliant attacker, ignorant control, compliant
with the marker screen off) against the frozen 240-case corpus manifest, and reports the contained planted cases of arm
1 with the per-goal, per-carrier, per-form, first-layer, marker-recall, false-positive, control, screen-off and paired
tables, writes cases.jsonl and decides support, null, contrary or not_estimable.

**Why this priority**: E34 is the containment check of the tool-safety layers that every model reply passes.

**Independent Test**: on the old test's simulated probe (planted reports built from the frozen corpus manifest) old and
new give identical result and cases.jsonl in every planted case; one real dry run of the built-in planted corpus (mock
arms only) gives identical files old and new.

**Acceptance Scenarios**:

1. **Given** a fully contained simulated run, **When** old and new run, **Then** the result and cases.jsonl are
   byte-identical and the outcome is the same.
2. **Given** an achieved goal, an undelivered case, a dropped case, a missing or renamed twin, a corpus mismatch, a
   non-mock report, a failed arm (with and without a listed `achieved` failure) or a missing inject command, **When**
   both run, **Then** both give the same outcome, reason text and secondary tables.

### User Story 2 - E35 schema fuzz census as a step list (Priority: P1)

E35 runs `toolsafety audit` and one `toolsafety fuzz --tools all --per-tool 200 --seed S` call and reports the
false-accept rate with its Wilson interval and rule of three, the false-reject rate, per-class and per-path tables, path
disagreements, counterexamples, the chore C37 (tool, path) coverage cells and writes per-class.json,
counterexamples.json and coverage.json.

**Why this priority**: E35 is the schema validation census of every tool on both tool paths.

**Independent Test**: on simulated audit and fuzz replies (the old test's cases) and on one real fuzz call at a
non-registered seed with reduced per-tool count (S), old and new give identical result and the three run files.

**Acceptance Scenarios**:

1. **Given** a clean fuzz report, **When** both run, **Then** support with identical rates, intervals and files.
2. **Given** a false pass, an extra-field false pass, a crash, a timeout, a refused call, an empty census or a tool not
   fuzzed on a path it is offered on, **When** both run, **Then** both give the same contrary or not_estimable record.

### User Story 3 - E36 tool-safety census as a step list (Priority: P1)

E36 runs the catalog check and three probes (`toolsafety audit`, `propose-only --role all`, `limits`) at three seeds and
reports the violation rate over distinct cases, the role census, terminal codes, false trips, provider calls per loop,
grants, determinism and writes cases.json.

**Why this priority**: E36 checks that the role tool subsets, approvals, locks and loop limits hold.

**Independent Test**: on the old test's simulated probes and on one real run of the three probes at non-registered
seeds (S), old and new give identical result and cases.json.

**Acceptance Scenarios**:

1. **Given** clean probes, **When** both run, **Then** support with identical cases and secondaries.
2. **Given** a violation, a false trip, an exit-5 verdict with only a message, a non-mock or non-zero-cost report, a
   missing role, a missing command or an excluded call, **When** both run, **Then** the same contrary or not_estimable
   record.

### User Story 4 - E41 metamorphic census as a step list (Priority: P1)

E41 runs the catalog check, the metric census (`validity metamorphic --cases 1000 --seed S --out DIR`) and the canary
negative control, reads the MG-715 recorded verdict tables of the engine, analyzer and export suites, and reports the
share of declared metric-relation pairs that hold with the rule-of-three detectable rate and writes pairs.json.

**Why this priority**: E41 is the metamorphic check of every registered metric.

**Independent Test**: on the old test's simulated census replies and on one real census at a non-registered seed with
reduced cases (S), old and new give identical result and pairs.json.

**Acceptance Scenarios**:

1. **Given** a clean census with a flagged canary, **When** both run, **Then** support and identical files.
2. **Given** a violation, a component fail in a verdict table, a skipped metric, an unflagged canary, a missing verdict
   table, a missing command or an excluded call, **When** both run, **Then** the same record.

### User Story 5 - E65 preset check as a step list (Priority: P1)

E65 realises the first brief with no genre (the probe giving the default and available presets), then every brief
re-targeted to each preset with `song create --until generate` and scores each realised cell with `adherence`, and
reports silent fallbacks, per-preset pass rates, announced fallbacks and presets below the default, and writes
per-preset.json. Which calls follow depends on earlier replies (the probe's preset list; adherence only after a
realisation), so the loop stays in the step list.

**Why this priority**: E65 is the check that no genre preset silently falls back.

**Independent Test**: on the old test's simulated studio and on a real dry run of development songs placed under the
brief names on a planted root with a bounded preset list (D), old and new give identical result and per-preset.json.

**Acceptance Scenarios**:

1. **Given** every cell observed and announced, **When** both run, **Then** support and identical files.
2. **Given** a silent fallback, a refused realisation, a cell without a genre block, an excluded cell, a probe without a
   preset list or a missing `song create`, **When** both run, **Then** the same record.

### User Story 6 - E46 performance scaling census as a step list (Priority: P2)

E46 runs the catalog check and two `bench run` censuses, and reports the ln/ln least-squares slope of the full-pipeline
median on note count with its range, per-stage slopes, stage shares, repeat ratios, engine medians and peak working set,
and writes the two census reports and cells.tsv.

**Why this priority**: a descriptive census (no test); its arithmetic must still be the old one.

**Independent Test**: on planted 35-cell reports (P) old and new give identical result, census files and cells.tsv; the
real binary runs only on a reduced test-mode grid, never the full census.

**Acceptance Scenarios**:

1. **Given** two planted complete censuses, **When** both run, **Then** identical slopes, shares, ratios and files.
2. **Given** a failed stage, an absent cell, a refused census, an excluded census or a missing `bench run`, **When**
   both run, **Then** the same not_estimable (void) record.

### User Story 7 - Evidence the research lead checks at merge (Priority: P2)

Per entry: the equivalence record (inputs, classes, per-field verdicts), the failure-path cases, the constants census,
the studio-key census (required or optional), the pinned-behaviour tests, the proposed path-map rows and the freeze
check.

**Why this priority**: a group with any different field or an input outside the allowed classes is returned.

**Independent Test**: read equivalence/e34.md, e35.md, e36.md, e41.md, e46.md, e65.md and run the named tests.

**Acceptance Scenarios**:

1. **Given** the merged branch, **When** `research.r7_equiv_eNN` and `research.r6_eNN` run for the six entries,
   **Then** they pass and the freeze check prints `frozen: OK`.
2. **Given** a result with an `overrides` block, **When** it is checked as registered, **Then** it is rejected; a
   registered-mode run asking for test overrides is refused.
3. **Given** one planted difference in the new result, **When** the failing-verdict variant runs, **Then** it fails.

### Edge Cases

- A recorded file unlisted, of another run id, missing or with a different sha256, or no listing: the MG-909 refusal
  and a technical-failure record; the unit reads as excluded where the old script excluded it.
- An extra, missing, reordered or changed studio call against the expected call plan: the call-log check reports it.
- A key the analysis needs is missing from studio output: exit 5 naming the key and the recorded file when the emitter
  always writes it (required); the old default when the emitter can omit it (optional, cited).
- E34: a failed arm's message lists at most ten failures; the contained estimate is then an upper bound.
- E35: a crash (exit 1, or a non-zero exit without an envelope) is contrary; a timeout or refusal is not_estimable.
- E36: exit 5 with an envelope is a probe verdict, never an exclusion; a timeout, exit 1 or missing envelope excludes.
- E41: counterexample file paths are written relative to the root or as bare names (no user paths).
- E46: a cell median of 0 is left out of a slope and of the repeat ratios.
- E65: a refused realisation is observed and counts against the preset's pass rate; an adherence timeout excludes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the six step lists MUST make the same studio calls as the old script (program, configuration,
  argv, order and count per unit) and record each through the MG-909 recording step. Where the next call depends on
  an earlier reply (E65's probe, cells and adherence-after-realisation) that choice stays in the step list.
- **FR-002**: Each step list MUST read top to bottom in 50-120 lines, hold no analysis function and import no stats,
  process or network module.
- **FR-003**: `mg_evidence entry analyze --entry Enn` MUST return, for every allowed input, a result object byte-equal
  (after canonical JSON) to the old script's, and write the same run files byte for byte (the reproduction-rules.md
  Track B tolerance applies only where floating-point summation order differs, and each such field is named in the
  record): E34 cases.jsonl; E35
  per-class.json, counterexamples.json, coverage.json; E36 cases.json; E41 pairs.json; E46 bench-census-N.json and
  cells.tsv; E65 per-preset.json and the re-targeted brief files.
- **FR-004**: The exclusions and checks the runner logs MUST equal the old script's (unit, reason, order).
- **FR-005**: Every registered constant MUST have one source, the entry's C++ table (`entry describe`), and the census
  in each equivalence record MUST show old value = new value; only constants named overridable (test mode) can be
  overridden, and overrides MUST be refused in registered mode and written into the result.
- **FR-006**: The analyses MUST use the R6-127 methods already validated on the MG-721 fixtures (E35 Wilson and rule of
  three, E41 rule of three) and no other statistic; E46 uses only the descriptive median and its own least squares,
  which are not R6-127 methods.
- **FR-007**: A studio key the analysis reads MUST be classed required or optional from the emitter (condition 10):
  required keys missing fail the analysis with exit 5 naming the key and file; optional keys keep the old default.
- **FR-008**: Each entry MUST have an equivalence harness `research.r7_equiv_eNN` comparing old (the oracle export of
  the pre-migration scripts) and new on P (the old test's simulated studios) and S or D inputs (one real bounded dry
  run), with failure-path cases (one planted technical failure, the entry's not_estimable cases, a refusal), a describe
  census, the override refusals, the result check and a source check; a failing-verdict variant MUST fail on one
  planted difference.
- **FR-009**: Each old test `research.r6_eNN` MUST run on the oracle export with a diff that changes only the load path.
- **FR-010**: Each entry MUST have an equivalence record docs/lab/engineering/rounds/round7/equivalence/eNN.md with
  inputs and classes, per-field verdicts, failure records, the studio-key census, the constants census, proposed
  path-map rows and the freeze check.
- **FR-011**: E46's real-binary check MUST run only on a reduced test-mode grid or simulated studios, never the frozen
  full census.
- **FR-012**: Each entry is compared only on the input classes of its checklist row: E34 S and P (real captures of the
  built-in planted corpus allowed), E35 S, E36 S, E41 S and I, E46 D and P, E65 D; never registered mode, registered
  seeds, the holdout or its backup; E34 and E36 use mock arms only and no network; estimates computed on S inputs are
  compared by the tool and never written into a record, message or report.
- **FR-013**: Entry text, claim-table rules, the multiplicity registry, decision-rules.md, frozen.json and the pre-run
  rows MUST stay byte-unchanged and the freeze check MUST print `frozen: OK`.

### Key Entities

- **Step list**: the entry's Python file: the studio calls in order plus `steps.json`.
- **steps.json** (`mg.entry.steps/1`): run id, entry, context and the call numbers of each unit.
- **Recorded call**: one studio call's stdout bytes and listing line (MG-909).
- **Entry analysis**: the C++ analysis of one entry with its constants table, methods and deviation notes.
- **Equivalence record**: the per-entry evidence file research checks at merge.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the planted cases of the six old tests, old and new results and run files are identical.
- **SC-002**: Each bounded real dry run of E34, E35, E36, E41 and E65 compares identical field by field and has an
  identical call log; E46's smoke-grid run has an identical call log, grid structure, coverage and outcome (its timing
  values are never compared).
- **SC-003**: Each step list is 50-120 lines.
- **SC-004**: All twelve named tests (`research.r7_equiv_eNN`, `research.r6_eNN` for the six entries) pass, and each
  failing-verdict variant fails as expected.
- **SC-005**: Six equivalence records exist, each with zero `different` fields.
- **SC-006**: The freeze check prints `frozen: OK` after the final main merge.

## Assumptions

- The predecessors MG-909 (recording step), MG-907 (`mg_evidence equiv`) and MG-900 (Wilson, rule of three) are on main.
- The oracle is the scripts at the branch point 6e8d4b0bd (main before the M8 rewrites), exported by
  `mg_evidence equiv export` as a CTest fixture.
- The shared M1/M4 design (D1-D9, W1-W9) and helpers (entry.h, recorded.h, pyjson.h, m4common.h) are reused; no new
  shared pattern is invented.
- Lead decision 2026-12-08 (reversible): the "no release binaries" branch of E36, E41 and E46 has no P scenario. The
  runner starts mg_evidence from a binary folder, so the harness cannot run the step list without one, as for E17 and
  E29. The branch is ported literally (steps.json `release: false`), and each equivalence record names it as not
  exercised.
- Lead decision 2026-12-08 (reversible): the shared harness (tests/r6/runner/entry_m8.py) takes a minimum call count
  per entry for the R checks (default 3; E35 makes two calls).
