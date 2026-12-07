# Feature Specification: Migrate E06 edit contracts to the CLI with its equivalence proof

**Feature Branch**: `feat/mg-930-934-migration-wave1` (group M1, MG-930..MG-934)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-931: Migrate E06 edit contracts to the CLI with its equivalence proof. Inputs S and P only; methods exact binomial and Wilson; pinned: lock-case geometry, CLI and MCP principals both exercised, refusal classes. Same shared M1 design as MG-930. E06 is adaptive (apply then read back), so the per-pair loop stays in the Python step list with per-step C++ calls for pair planning and the pair row, and one final analyze. Cases from studio lab lock-cases --mode e06 (MG-922)."

Scope source: docs/lab/engineering/rounds/round7/round7-plan.md, entry MG-931; acceptance source:
docs/lab/paper/v2/equivalence-checklist.md section 1 conditions 1-9, row O10, section 5.5 and the E06 row; research
plan-v3 review B1 and B2. Shared M1 design: specs/930-mg-930-migrate-e02-to-cli/research.md D1-D9.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read and run E06 as a short list of steps (Priority: P1)

A reviewer reads scripts/experiments/e06/analysis.py top to bottom and sees the experiment: get the frozen case set from
the studio, then for each pair import a fresh workspace, snapshot it, ask the E06 analysis command for the pair plan
(lock window, concurrent change, the case's own change, or the reason the pair cannot be observed), lock the region as
the person, apply the other principal's concurrent change, apply the case principal's proposal through the CLI or the
MCP host, snapshot again, ask the analysis command for the pair row, and finally ask it for the result. No song
geometry, note matching, refusal classification or statistics is left in the script.

**Why this priority**: the owner's amendment asks for readable experiment Python; E06's 565 lines are mostly song
geometry and classification that belong in C++.

**Independent Test**: count the script's lines (50-120); a source scan finds no geometry, matching, classification or
statistics; a dry run on a planted root writes the same files as the old script.

**Acceptance Scenarios**:

1. **Given** the migrated script, **When** a reviewer reads it, **Then** it is 50-120 lines and each step is one studio
   or MCP call, one recording, or one call of the E06 analysis command.
2. **Given** a dry run on a planted root of synthetic songs, **When** E06 runs, **Then** the run folder holds the
   same cases.json, cases-result.json and result.json as the old script plus the recorded listing.

---

### User Story 2 - Prove old and new compute the same thing (Priority: P1)

Research checks that every pair row, the false-refusal rates, the binomial tests, the Wilson intervals, the
secondaries and the outcome are identical old vs new on synthetic and planted inputs only.

**Why this priority**: an unproven move is a deviation; a group with a different field is returned before merge.

**Independent Test**: `mg_evidence equiv run --entry E06 --old-rev <oracle> --inputs synthetic|planted` and
`mg_evidence equiv report`: every field identical.

**Acceptance Scenarios**:

1. **Given** synthetic songs (non-registered seeds) on a planted root and a bounded number of pairs, **When** old and
   new run, **Then** cases-result.json and result.json compare identical.
2. **Given** the old test's planted cases (all commit, a fifth of adjacent proposals refused by the lock check, a lost
   concurrent change, a refused disjoint proposal, a missing command, a crash, a tampered case set), **When** they run
   old and new, **Then** the outcome, reasons and records match.
3. **Given** one planted technical failure, one not_estimable case and one not_run case, **When** old and new run,
   **Then** they give the same records.

---

### User Story 3 - Keep constants and pinned behaviours safe (Priority: P2)

Every registered E06 constant is reported by the E06 analysis command's describe output; overrides exist only in a
visible test mode; the pinned behaviours each have a test.

**Why this priority**: research blocker B1 and the E06 row's pinned behaviours.

**Independent Test**: describe vs old constants; the override cases; the pinned tests.

**Acceptance Scenarios**:

1. **Given** describe, **Then** every registered constant (SEED, P0, SIZES, PRINCIPALS, LOCK_SCOPE, STALE,
   LOCK_REASONS, HARMONY_ROLES, LEAD_ROLES, LOCK_BARS, FAR_BARS, the method notes and the C13 not-representable
   reason) appears with the old value.
2. **Given** the frozen case set from `studio lab lock-cases --mode e06`, **Then** it equals the committed cases.json
   byte for byte and the lock window, concurrent target and own change chosen per pair equal the old geometry.
3. **Given** the case set, **Then** both principals (CLI and MCP) are exercised and the refusal classes (lock_scope,
   stale, other, including the named merge-conflict reasons) equal the old classification.

---

### Edge Cases

- No release binaries: not_estimable "no binaries for configuration release" as today.
- cases.json differs from the studio's frozen case set: not_estimable with the old reason text.
- A required studio command missing from `--help`: not_estimable naming the missing commands.
- Import, snapshot, head, lock or apply crash or timeout: the pair is `excluded: <step>` and the runner exclusion is
  recorded with "timeout" or "crash exit N".
- No qualifying lock window, no concurrent target, no harmony and lead tracks, a refused lock step or concurrent
  change: the pair is `not_observed: <reason>` with the old text, which makes the outcome not_estimable.
- No adjacent locks-on pair observed: not_estimable.
- No binomial test reaches power 0.8 at n: the MDE is p0 with the old note.
- A recorded file or step file that is unlisted, from another run, missing or with another sha256: refused with the
  MG-909 reason and a technical-failure record.

## Clarifications

### Session 2026-12-07

- Q: How does an adaptive entry call the C++ code per pair? -> A: `mg_evidence entry step --entry E06 --step
  plan|propose|row --run DIR --case ID [--tag TAG]` (`--tag` names the proposal for `propose`), each reading only listed recorded files and step files of the same run and
  printing its answer as canonical JSON, recorded in the run folder; the final `entry analyze` reads the recorded step
  answers (reversible lead decision, extends the shared design of MG-930 D2).
- Q: Studio output files (snapshot song JSON) and MCP responses are not stdout recordings (MG-909 records stdout of
  studio calls only). How does the analysis read them? -> A: the step list copies each output file and each MCP
  response into the run folder's `steps/` folder and lists it in steps.json with its sha256 and the producing call
  number or attempt sequence; the analysis refuses a step file whose producing call is not in the listing or attempts
  log, or whose sha256 differs (reversible lead decision).
- Q: Which revision is the oracle? → A: The last commit on the group branch before the E06 script is rewritten (the
  merge-base with main at implementation time), named in the equivalence report; the old test loads its export.
- Q: What is E06's not_run case? → A: The runner's own not_run record for the entry (a dry run whose preflight stops
  the entry before analysis); old and new give the same record. The "no binaries for configuration release" record
  is the planted technical-failure-adjacent not_estimable case kept as today.
- Q: How are dry runs bounded? → A: Through the runner's dry-run pair bound or the test-overrides mode (at most 8
  pairs, both principals and every condition the bound reaches), never by editing SIZES or cases.json.
- Q: What if the MCP host binary is absent in a dry run? → A: The same record as the old script (the MCP apply
  reports a technical status and the pair is `excluded: case proposal` or `excluded: concurrent change`); no fallback
  to the CLI principal.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e06/analysis.py MUST become a plain step list of 50-120 lines keeping `analyze(ctx)`
  and containing no song geometry, note matching, refusal classification or statistics; a source check fails on a
  planted one.
- **FR-002**: The frozen case set MUST come from `studio lab lock-cases --mode e06` (MG-922) and be compared with the
  committed scripts/experiments/e06/cases.json; a difference gives the old not_estimable record; cases.json stays
  byte-unchanged and is copied into the run folder as today.
- **FR-003**: The pair plan (bar ticks honouring metre changes, qualifying windows, the lock window by rank, the far
  concurrent target, the case's own change per kind, the RT-C07-2 setup, new velocity) MUST be computed by the E06
  analysis command from the recorded start snapshot and equal the old choice for every pair compared.
- **FR-004**: The MCP proposal score (song.read score with the case's changes applied) MUST be built by the E06
  analysis command; the MCP calls themselves (song.read, song.propose, song.promote preview and apply) stay in the
  step list with the same arguments and order.
- **FR-005**: The pair row (committed, error code with the named merge-conflict reasons, refusal class, semantic flag
  count, concurrent and own changes present, locked material intact) MUST be computed by the E06 analysis command from
  the recorded apply results and the pre and final snapshots, equal to the old row.
- **FR-006**: The old studio calls (`--help`; per pair `snapshot`, `info`, `lock add`, `lock remove` for locks off,
  `edit apply` for the CLI principal) and the MCP calls MUST keep their arguments, order and count per pair; the new
  declared calls are `lab lock-cases` and the analysis step calls; the call-log check reports an extra, missing,
  reordered or changed call.
- **FR-007**: Every analysis read MUST be of a listed recorded file or a listed step file of the same run with a
  matching sha256, refusing otherwise with `recorded.no_manifest`, `recorded.unlisted`, `recorded.other_run`,
  `recorded.missing` or `recorded.hash_mismatch` and a technical-failure record.
- **FR-008**: The final analysis MUST compute the same summary as the old `summarize` and `analyze`: primary
  false-refusal rate of adjacent locks-on pairs (both principals pooled), one-sided exact binomial p against 0.10,
  Wilson 95% interval, the binomial MDE with its note, the five secondaries with exact binomial p, the disjoint
  check, lost accepted changes (first 50 cases), overlapping refused and lock leaks, locked material changed, stale and
  other refusals, refusal codes, semantic flags, the RT-C07-2 commit share, any refusal of adjacent locks-on pairs,
  per-principal counts, the outcome rule (contrary on defects, support, null with its reason, not_estimable) and the
  lock-leak note.
- **FR-009**: The E06 analysis command MUST report every registered constant through `describe`; overrides only in
  the test mode that writes `overrides` into result.json and the run manifest, refused in registered mode and rejected
  by the registered result check, one planted case each.
- **FR-010**: tests/r6/e06/test_e06.py MUST point at the oracle export of `mg_evidence equiv export --old-rev` with a
  load-path-only diff; new tests MUST cover each pinned behaviour (lock-case geometry, both principals, refusal
  classes) and the refusals against the new code.
- **FR-011**: Equivalence MUST be mechanical (`mg_evidence equiv run|compare`) on synthetic songs from non-registered
  seeds and planted cases only (the E06 row allows S and P), at most 8 pairs per dry run (runner bound or test
  overrides, never an edit of SIZES or cases.json); the oracle is the pre-rewrite revision named in the report; never registered mode, the
  R6-004 songs as run inputs, the holdout, its backup or the sealed briefs; estimates on S inputs are never written to a
  report or message; numbers differ only within reproduction-rules.md Track B tolerances where floating-point order
  differs.
- **FR-012**: The feature MUST deliver docs/lab/engineering/rounds/round7/equivalence/e06.md: inputs and classes,
  per-field verdicts, failure records, constants census, code-identity fields and proposed path-map rows.
- **FR-013**: Every field the E06 analysis reads from studio or MCP output MUST appear in a fixture captured from the
  real studio or MCP host on S input; a key-presence test fails otherwise.
- **FR-014**: Entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows MUST stay
  byte-unchanged; `freeze --check` passes.
- **FR-015**: CTest MUST register `research.r7_equiv_e06` and keep `research.r6_e06` passing.

### Key Entities

- **Case**: case id, song, principal, condition, locks, kind, rank, expected decision (frozen set).
- **Pair plan**: lock window (track, start/end bar, tick range), concurrent changes, own changes, or a not_observed reason.
- **Pair row**: the case plus status, committed, error_code, refusal, concurrent_present, own_present, locked_intact,
  semantic_flags, lock, note.
- **Step file**: a studio output file or MCP response copied into the run folder, listed with sha256 and producer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The E06 script is 50-120 lines with zero geometry, matching, classification or statistics functions.
- **SC-002**: 100% of compared fields on S and P inputs are identical; 0 different.
- **SC-003**: 3 of 3 failure-path cases and 7 of 7 old planted cases give the same records; 5 of 5 refusals and the
  extra and reordered call cases give their record.
- **SC-004**: 100% of registered constants in describe with the old value; 2 of 2 override cases refused.
- **SC-005**: each of the 3 pinned behaviours has a passing test; `ctest -R "^(research\.r7_equiv_e06|research\.r6_e06)$"`
  passes; `freeze --check` passes.

## Assumptions

- MG-909, MG-907, MG-922, MG-900 and the shared entry command of MG-930 are on main or in this group before
  implementation; until then only specify..analyze run.
- Synthetic songs are generated (seeded, non-registered seeds) MGL songs written on a planted root under the song
  names the frozen case set uses, so the case set stays the frozen one.
- Workspace import (`ctx.workspace_import`) is a runner setup call (not a recorded file) as in MG-909; it stays in the
  step list unchanged.
- The old script stays in git history as the oracle; shared Python modules are untouched.
- E06 has no entry-specific realise variant.
