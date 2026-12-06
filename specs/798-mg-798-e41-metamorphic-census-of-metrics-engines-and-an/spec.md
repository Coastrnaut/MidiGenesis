# Feature Specification: E41 metamorphic census of metrics, engines and analyzers (MG-798, pre-build)

**Feature Branch**: `feat/mg-797-806-exp-prebuild3`

**Created**: 2026-12-06

**Status**: Draft (pre-build; run of record pending MG-769)

**Input**: MG-798 (R6-143), preregistered entry E41 (docs/lab/round6/experiments-r6.md#e41, entry sha256
`76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`), weight check, no claim family, moves no claim
reason. Pre-build under CLAUDE.md schedule rule 1: the only open predecessor is MG-769 (evidence build R6-230); the
metric relation census command (MG-722), the engine, analyzer and export suites (MG-715) and the validated statistics
(MG-721) are in this branch. Question (E41): do registered metrics, catalog engines and analyzers obey their declared
metamorphic relations?

## Clarifications

### Session 2026-12-06

Answers recorded from the R6-143 Spec Kit prompt (Q1-Q4); nothing asked.

- Q: Can tolerances change after seeing data? -> A: No; tolerances and declarations are frozen in the R6-138 table.
  The entry text names the table but carries no hash, so the result records the product manifest's
  `relation_declarations_sha256` and the analysis passes no tolerance option (FR-005, Assumptions).
- Q: How are inapplicable cases treated? -> A: Counted per relation and reason (e.g. transposition out of MIDI range),
  never treated as passes; a pair with no passed case is unchecked (FR-002, Edge Cases).
- Q: What happens to violations found? -> A: They are the result, reported with shrunk counterexamples; product fixes
  are separate bugs and never re-run into this entry (FR-004).
- Q: Does this feature contact a provider or change offline behaviour? -> A: No. Offline only, zero outbound
  connections, 0 USD; no model is involved and no recorded LLM data is used (SC-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Declared-pair census with a negative control (Priority: P1)

The research lead reads the primary: the count and share of metric-relation pairs declared `invariant` or
`equivariant` that hold on every generated case, the violating pairs with their shrunk counterexamples and seeds, and
whether the negative control (the harness canary, a pitch-order metric declared invariant under transposition) was
flagged. The check passes only with zero violations on every declared pair and a flagged canary.

**Why this priority**: it is E41's registered primary and falsifier.

**Independent Test**: `research.r6_e41` runs the analysis on a simulated studio CLI with planted census replies and
checks the counts, the listed counterexamples and the outcome.

**Acceptance Scenarios**:

1. **Given** a census where every declared pair holds and the canary is flagged, **When** the analysis runs, **Then**
   the share is 1, the detectable rate (rule of three, 3 / cases) is stated and the outcome is `support` (check passes).
2. **Given** one declared pair with a violation, **When** the analysis runs, **Then** that metric and relation are
   named with the counterexample's seed and size and the outcome is `contrary`.
3. **Given** a canary run that reports no violation, **When** the analysis runs, **Then** the outcome is
   `not_estimable` (the harness cannot detect violations; the run is void).
4. **Given** a census in which the product skipped metrics (its `skipped` list is not empty), **When** the analysis
   runs, **Then** the outcome is `not_estimable` (never a pass). Unchecked pairs alone, which make the product label a
   census `incomplete`, are listed and do not void the census.

---

### User Story 2 - Engines, analyzers and per-relation counts (Priority: P2)

The lead reads per relation and per metric family the violation, inapplicable and unchecked counts, the shrunk
counterexample sizes, and the engine, analyzer and export verdicts.

**Independent Test**: planted recorded verdicts with a `fails` row appear in the component block and turn the outcome
`contrary`; planted inapplicable counts appear per relation and are never counted as passes.

---

### User Story 3 - Registered run of record (Priority: P1, open)

After MG-769 passes, the lead runs `python -I scripts/experiments/run_experiment.py E41` on the evidence build from a
clean tree; the result is recorded under docs/lab/engineering/rounds/round6/results/E-41/ (result.md, manifest.json,
pairs.json, counterexamples/). This task stays open here.

### Edge Cases

- A pair whose every case was `unknown` (metric undefined on the case) or `not_checkable` is unchecked: it is neither a
  pass nor a violation and is listed (Q2: inapplicable cases are never passes).
- Pairs declared `undeclared` or `known-change` are outside the primary and reported as counts only.
- A census call that crashes or times out is a technical exclusion (counted, listed); the census is then incomplete
  and the outcome `not_estimable`; the call is never resent.
- A relation the product offers beyond the entry's list (velocity scaling) is reported in the per-relation block and
  enters the primary only through its declared pairs, with a method note.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis MUST call the product only through `midigenesis_ws studio validity metamorphic` (runner
  `ctx.studio`, release configuration), after checking the catalog lists it: the metric census with every metric and
  every relation at 1,000 generated cases and seed 20261203 (`--cases 1000 --seed 20261203 --out <run>/counterexamples`),
  and the negative control `--component canary` at the same seed. Fixed case counts, no early stop (the entry's stopping rule); a time-budget stop is reported as incomplete.
- **FR-002**: Primary: among metric-relation pairs of kind `invariant` or `equivariant`, a pair holds when it has no
  violation and at least one passed case; count and share of holding pairs over declared pairs; the detectable rate
  per holding pair is the rule-of-three bound 3 / passed cases (validated `rule_of_three`), stated as the maximum over
  pairs and at the nominal 1,000 cases (about 0.003).
- **FR-003**: Engines, analyzers and exports: the verdict tables of the MG-715 suites, read from their recorded files
  (tests/r6/metamorphic/{engines,analyzers,export}/verdicts.json, which CTest checks equal to the suites' computed
  tables on the same commit), with their sha256 in the result; a `fails` verdict is a violation of a declared pair.
- **FR-004**: Outcome: `support` (check passes) when no declared metric pair and no component verdict has a violation
  and the canary is flagged; `contrary` when any has a violation (each named with relation, seed, counterexample size
  and counterexample file; fixes are separate bugs, never re-run into this entry); `not_estimable` with a reason when the command is missing, a call is excluded, the product
  skipped a metric (non-empty `skipped` list), or the canary is not flagged. The primary's mde is `not_applicable` (check: counts, no
  interval, no p).
- **FR-005**: Secondaries: per relation and per metric family (the id prefix) the pair counts by state (held,
  violated, unchecked, not checkable); inapplicable case counts by reason; shrunk counterexample sizes (notes after
  shrinking vs before); the identity-case count per relation (cases whose transform is the identity, which must not
  violate); canary detection; the relation-declarations sha256 and registry size from the product manifest.
- **FR-006**: The analysis declares its method notes (DEVIATIONS) for every preregistration mismatch (Assumptions).
- **FR-007**: `research.r6_e41` MUST test the analysis on a simulated studio CLI (stories 1-2, exclusions, missing
  command, incomplete census), refuse network and process modules, and dry-run the real entry with the slot binaries
  bounded to a few cases when `midigenesis_ws` is present (never of record), printing `skip: ...` otherwise.
- **FR-008**: The run-of-record task stays open with a divergence note: pass needs the frozen-build run after MG-769.

### Key Entities

- **Pair**: metric, relation, kind, cases, applied, passed, violations, unknown, not_checkable, inapplicable,
  identity, state (held, violated, unchecked), counterexample (seed, notes before and after).
- **Component verdict**: suite, component, relation, verdict, cases, applied.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a planted census where all declared pairs hold and the canary is flagged, the analysis reports share 1
  and outcome support; one planted violation (metric or engine) turns it contrary with the pair named.
- **SC-002**: Each planted fault (canary not flagged, incomplete census, missing command, excluded call) yields
  `not_estimable` with its reason.
- **SC-003**: Offline only: 0 USD, no provider, no recorded model data.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e41)$"` passes.

## Assumptions

- Preregistration mismatches (stated here; the frozen entry is not edited): (1) the song arm (24 R6-004 songs x 3
  seeds) is not reachable: `studio validity metamorphic` takes no song and runs generated cases only, so the census is
  the 1,000 generated cases per pair; (2) the engine, analyzer and export verdicts come from the MG-715 suites'
  recorded tables (equal to the computed tables by CTest on the same commit), not from a studio command run by this
  entry; (3) there is no identity relation in the command; the identity baseline is the identity cases inside each
  run (counted per relation); (4) the negative control is the product's harness canary (`canary.mean_pitch` declared
  invariant under transposition) rather than a random pitch remap; (5) the command also checks velocity scaling, which
  the entry does not list.
- Tolerances and declarations are frozen in the product (R6-138 table, sha256 recorded from the manifest); they are
  never changed after seeing data.
