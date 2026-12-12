# Feature Specification: Invariant-only tests for the 18 entries (MG-1016, F31-B)

**Feature Branch**: `round8/mg-1015-1017-crosswalk` (group G4; spec folder `specs/1016-mg-1016-invariant-only-tests-18-entries`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: User description: "MG-1016 (Round 8, handle F31-B, group G4): invariant-only tests for the 18
invariant-tests entries of the MG-1015 crosswalk plus the step-loop and by-construction invariants kept from E29 and
E31. Acceptance R8F31-AC02, AC04, AC05. Dev/synthetic/planted inputs only. New tests only. Each invariant maps to a
named test in a retained-invariant map that MG-1085 reads before retiring an entry harness."

Plan entry: `docs/lab/engineering/rounds/round8/round8-plan.md` MG-1016 (dependency MG-1015; files
`tests/evidence/entries/m*` new tests only; shared files S8, second writer after MG-1015). Master plan: R8F31 and
its acceptance references AC02, AC04, AC05 (`round8-master-plan.md` section 6).

## Background

The MG-1015 crosswalk proposes that 18 entries keep only their invariants as tests ("invariant-tests") and that two
retire rows keep one invariant each (E29's step-loop failure, E31's by-construction rule). Today those invariants are
proven only inside each entry's old harness (`tests/r6/eNN/`), which MG-1085 deletes when the entry retires. Before
that can happen, each kept invariant needs a named test that stays, and a reviewer needs one place that says which
test keeps which invariant and which invariants still have no retained test.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One map names the test that keeps each invariant (Priority: P1)

A reviewer (research or the MG-1085 implementer) opens the retained-invariant map and finds, for every
invariant-tests entry of the crosswalk and for E29 and E31, each kept invariant with the test that keeps it and that
test's kind: a new invariant test of this feature, a retained test that survives the entry's retirement, a
harness assertion that retires with the entry (must be ported first), or pending (no test yet). A check fails when
the map and the crosswalk disagree or a named test does not exist.

**Why this priority**: it is the precondition MG-1085 reads; without it, retiring a harness could silently drop an
invariant (R8F31 exit: "retained invariant/mutation map").

**Independent Test**: CTest `evidence.r8_invariant_map` on the committed map and the configured test list.

**Acceptance Scenarios**:

1. **Given** the crosswalk's 18 invariant-tests rows and the E29 and E31 rows, **When** the map check runs, **Then**
   each of those 20 entries has at least one map row and the check prints the count per kind.
2. **Given** a planted map without any row for one invariant-tests entry, **When** the check runs, **Then** it fails
   naming that entry.
3. **Given** a planted map row naming a test that is not registered, **When** the check runs, **Then** it fails naming
   the row and the test.
4. **Given** a planted map row with an unknown kind, or a `pending` row that names a test, **When** the check runs,
   **Then** it fails naming the row and field.
5. **Given** the committed map, **When** the check runs, **Then** it lists every entry that still has a `harness` or
   `pending` row as "not yet retirable" (information for MG-1085, not a failure).

---

### User Story 2 - A failed iteration of a step loop is kept, never skipped (Priority: P1)

An analyst runs an entry whose step loop has one failed iteration (a timed-out seed, a crashed song). The result keeps
the failed attempt in the call listing and in the record (excluded and named, or a technical-failure row) and counts
only the paired units; it never drops the attempt silently.

**Why this priority**: R8F31-AC02.

**Independent Test**: CTest `evidence.r8_inv_step_loops` on recorded dev cases.

**Acceptance Scenarios**:

1. **Given** the E17 recorded dev case where one seed timed out, **When** the entry analysis runs, **Then** the call
   listing keeps the timed-out attempt (exit `timeout`), the primary n is 24 units valued over the paired seeds, and
   no unit is dropped from the record (24 units counted, none listed as excluded).
2. **Given** the E17 recorded dev case where every seed of song main-12 failed, **When** the analysis runs, **Then**
   main-12 is named in the excluded technical units and n is 23.
3. **Given** the E17 recorded void case with the failed song, **When** the analysis runs, **Then** the written raw
   table keeps main-12 as a technical-failure row.
4. **Given** E06 and E29 (their old harnesses build the failing iteration in code, with no recorded archive),
   **When** the map is read, **Then** their step-loop invariant names the harness assertions that prove it today
   (E06-22 in `research.r6_e06`, E29-21 in `research.r6_e29`) with kind `harness`, so MG-1085 must port them before
   retiring those harnesses.

---

### User Story 3 - E42 pair inputs that do not match are refused by name (Priority: P2)

An analyst runs E42 with a paraphrase set whose file differs from its manifest, or with a step record whose
paraphrase list does not match the set. The analysis refuses and names the exact file or brief; it never pairs
inputs by guessing.

**Why this priority**: R8F31-AC04.

**Independent Test**: CTest `evidence.r8_inv_pair_fields` on recorded dev cases and planted step records.

**Acceptance Scenarios**:

1. **Given** the E42 recorded dev case whose set file main-07.json changed, **When** the analysis runs, **Then** the
   outcome is not_estimable, the reason names main-07.json and no studio call is listed.
2. **Given** a planted E42 run whose step record lists one paraphrase fewer for one brief than the set has, **When**
   the analysis runs, **Then** it is refused with a validation error naming that brief.
3. **Given** the E42 recorded dev case with a paraphrase parse failure, **When** the analysis runs, **Then** that pair
   is kept with its parse failure named and is not counted as agreeing.

---

### User Story 4 - E31 B equal to C is reported as by construction, not as an effect (Priority: P2)

An analyst runs E31 on a dev fixture where arm C's replies equal arm B's. The record reports the B-C comparison as
an ordinary row with estimate 0 and carries `b_c_by_construction` true; the primary result is unchanged. Whether the
approved estimand should instead be not_estimable is a research decision recorded, not made, here.

**Why this priority**: R8F31-AC05.

**Independent Test**: CTest `evidence.r8_inv_by_construction`.

**Acceptance Scenarios**:

1. **Given** the E31 recorded support case with arm-C link replies made byte-equal to arm B's, **When** the analysis
   runs, **Then** the B-C row has estimate 0 over the unrelated albums, `b_c_by_construction` is true and the primary
   outcome stays support.
2. **Given** the same case, **When** the analysis runs twice, **Then** the two records are byte-identical (no
   retrospective edit of a result).

### Edge Cases

- Entries whose invariant is product behaviour (validator negatives, stale-revision refusal, egress guard, parser
  fuzz) map to existing product tests that are not part of any entry harness (kind `retained`).
- E51 and E52: their invariant (independent theory oracle boundary) belongs to F34 (MG-1049, MG-1050); until those
  land their rows are `pending` with the successor named.
- E41: the metamorphic relations belong to F13; rows are `pending` with F13 named unless a retained test exists.
- E08's recovery invariant (R8F31-AC06) belongs to MG-1085 (X06); its row is `pending` with MG-1085 named.
- A recorded archive that is missing or fails its manifest hash: the invariant test fails (no silent skip).
- No test here runs a studio process, a provider, a registered run, or reads `out/` or the holdout.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST hold a retained-invariant map with one row per (entry, invariant): entry id,
  invariant (one line), kind (`native-new`, `retained`, `harness`, `pending`), test (a registered CTest name, or `-`
  for pending), assertion (the assertion id inside the test, or `-`), successor (who ports or owns it), notes. A
  `retained` test that proves only part of the invariant MUST say `partial` in notes, and the entry then keeps its
  `harness` row.
- **FR-002**: The map MUST cover every crosswalk row with disposition `invariant-tests` (18 entries) and the kept
  invariants of E29 and E31; every map entry id MUST be a crosswalk id.
- **FR-003**: A map check (CTest `evidence.r8_invariant_map`) MUST fail, naming entry and field, on: an uncovered
  invariant-tests entry; an unknown entry; an unknown kind; a non-pending row without a test; a pending row with a
  test; a named test not registered in the configured test list; a `native-new` row whose test is not one of this
  feature's tests. It MUST print counts per kind and the list of entries not yet retirable (any `harness` or
  `pending` row).
- **FR-004**: The map check MUST include a planted self-test of each FR-003 failure (CTest
  `evidence.r8_invariant_map_selftest`).
- **FR-005**: `evidence.r8_inv_step_loops` MUST assert scenarios 1-3 of User Story 2 on the E17 recorded dev cases,
  with hand-written expected values.
- **FR-006**: `evidence.r8_inv_pair_fields` MUST assert scenarios 1-3 of User Story 3 (E42), with hand-written
  expected values.
- **FR-007**: `evidence.r8_inv_by_construction` MUST assert scenarios 1-2 of User Story 4 (E31), with hand-written
  expected values.
- **FR-008**: The new tests MUST use only committed dev inputs (recorded dev archives verified against their manifest
  hashes) and planted changes made at test time in a scratch folder removed at exit; they MUST NOT start a studio
  process, call a provider, run a registered entry, read `out/` or the holdout.
- **FR-009**: Each new test MUST be shown to fail on at least one planted mutation of its input (a changed expected
  outcome is caught); the runs are recorded as feature evidence.
- **FR-010**: No entry code (`tools/evidence/entries/**`), `scripts/experiments/**`, registration file, old harness
  (`tests/r6/**`) or the MG-1015 crosswalk changes in this feature.
- **FR-011**: The tests are offline, Qt-free and written in C++ and CMake only.
- **FR-012**: A `retained` row MUST NOT name a `research.r6_*` test (registered from `tests/r6/`) or a
  `research.r7_equiv_*` harness, and a `harness` row MUST name a `research.r6_*` test; the map check fails otherwise.

### Key Entities

- **Map row**: (entry, invariant, kind, test, assertion, successor, notes).
- **Crosswalk row** (MG-1015): read-only input (disposition, successor).
- **Recorded dev case**: a committed recorded input (cases/<case>.json + blobs) that builds a run folder.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 20 of 20 entries (18 invariant-tests + E29 + E31) have at least one map row; 0 named tests missing.
- **SC-002**: The map check detects each of its planted failures (at least 8: the 7 of FR-003 and FR-012) and passes on the committed map.
- **SC-003**: 3 new invariant tests pass with hand-written expected values covering AC02 (3 scenarios), AC04 (3) and
  AC05 (2).
- **SC-004**: Each new test fails on at least 1 planted input mutation (recorded evidence).
- **SC-005**: 0 changes to entry code, registration files, `scripts/experiments/**`, `tests/r6/**` or `out/`.

## Assumptions

- The recorded dev archives under `tests/r6/eNN/` (E17, E31, E42) stay until MG-1085; the map names them as the
  fixtures the new tests consume, so their retirement moves them rather than deleting them.
- E06 and E29 have no recorded archive; porting their step-loop failure cases to a retained native test is MG-1085's
  precondition (kind `harness` rows), not this feature's (owner rule: new tests only, no harness rewrite here).
- AC05's final estimand (ordinary row or not_estimable for B = C) is a research decision; this feature asserts the
  merged contract and records the open decision.
- The map is plain tab-separated text beside the tests.
- Dependency: MG-1015 (the crosswalk `tests/evidence/entries/crosswalk/entries.tsv` is read-only input; its
  `evidence.r8_call_provenance` test is named as a retained test for E17).

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended reversible default (lead decision, recorded here).

- Q: Where do the map and the new tests live? → A: one new folder `tests/evidence/entries/minv/` (matches the plan's
  `tests/evidence/entries/m*`): `invariants.tsv`, the map check script and its self-test, one C++ test program with
  three test modes, and its `CMakeLists.txt`.
- Q: How does the map check know which tests are registered? → A: it reads the configured test list of the same
  build tree (`ctest --show-only=json-v1`), so it is registered only in builds that have the evidence library and the
  recorded-case harness (the full build); the core-only build skips it.
- Q: How is FR-009's mutation shown continuously rather than once? → A: each new test mode takes `--mutate`, which
  changes one planted input so the invariant no longer holds; each is also registered as a `WILL_FAIL` CTest
  (`evidence.r8_inv_<name>_mutant`), and one run log per mutant is kept as feature evidence.
- Q: Which tests may a `retained` row name? → A: only a CTest name that exists in the configured list and is not
  under `tests/r6/` (the harnesses MG-1085 retires) nor a `research.r7_equiv_*` harness; when no such test is found
  for an invariant, the row is `pending` with the owner named. Nothing is guessed.
- Q: What does the E42 planted step record refusal look like? → A: exit 5 (validation) with error code
  `entry.validation.steps` and a message naming the brief, as merged; the test asserts the code and the brief id.
