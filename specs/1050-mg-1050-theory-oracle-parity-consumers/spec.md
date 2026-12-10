# Feature Specification: Independent theory oracle, part b: parity and consumers (MG-1050, F34-b)

**Feature Branch**: `round8/mg-1047-1050-oracles`
**Created**: 2026-12-09
**Status**: Draft
**Input**: Round 8 plan F34-b (plan group G11): parity of the native theory oracle `mg_oracle_theory` (MG-1049) with
the clean-room Python reference, and the consumers that move to it. Acceptance R8F34-AC05 and R8F34-AC06.

## Background

MG-1049 builds the native oracle from the Python reference and anchors it with hand goldens. This feature proves the
two agree on the whole development set, then lets the existing consumers use the native oracle: the product theory
check test (`core.r6_theory_voice_checkers`, today calling the Python reference) and the E51/E52 boundary (today the
entries call the reference in process). The Python reference stays as the parity oracle (owner rule "Round 8 all
C++": the reference is kept until research retires it). The entry call sites in `scripts/experiments/e51|e52` change
only after the run window (crosswalk start "PRE (entry call sites: WIN)"); this feature prepares and tests the
boundary on synthetic replay now.

## Clarifications

### Session 2026-12-09

- Q: Which passages make up the parity grid, given a version 1 set (415) and a version 2 set (158)? → A: The 415
  version 1 passages under definitions 1 and 2, and the 158 version 2 passages under definitions 2, each with `kk` and
  `temperley`: 1,976 runs per program (415 x 2 x 2 + 158 x 2).
- Q: How is the Python reference run in the parity test, one process per passage or a batch script? → A: One `check`
  process per run through its command line, exactly as consumers call it (no new Python file); the test's timeout is
  1,800 s and it reserves 2 processors.
- Q: Where is the parity test driver written? → A: A CMake script driver beside the oracle (tests/oracles/theory),
  judged by exit code, as MG-1037/MG-1049 (owner rule: test harnesses in C++/CMake, no new Python).
- Q: What does the E51/E52 boundary test compare against? → A: Hand-written expected findings for 6 synthetic replay
  passages (3 per entry, built from the entries' own passage shapes, not from experiment outputs), plus two planted
  oracle failures (a stub that exits 5 and one that prints invalid JSON).
- Q: Does "product link denied" need a new guard case? → A: No new case: the existing planted product-link case of the
  guard covers it; this feature requires `mg_oracle_theory` in the guard's real list and the guard green.

### Session 2026-12-09 (research protocol review 2026-12-09 via PM)

- Q: Who classifies and rules on a parity difference? → A: (T4) Every difference beyond FR-002's fallback is written to
  the parity log as a divergence row; engineering proposes a class by the written definition (oracle port defect,
  Python reference defect, product defect, spec ambiguity) and research rules; an oracle defect is fixed only under a
  dated deviation entry with the whole grid rerun; no silent edit of the oracle, the goldens or the tolerances
  (FR-013).
- Q: How is the use of product-generated development passages disclosed? → A: (T6) As a known shared input in the
  parity log header and the oracle protocol: the passages come from the product fixture generator, which limits
  coverage but not correctness of the comparison; MG-1049's hand goldens remain the only independent anchor (FR-014).
- Q: What does a green parity result claim? → A: (T9) Port fidelity only: the native oracle reproduces the frozen
  Python reference on the grid; it does not show either is correct. The log and the protocol say this in one sentence
  and name the reference protocol's frozen file list that was checked (FR-014).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Whole-set parity with the Python reference (Priority: P1)

A reviewer needs evidence that the native oracle says exactly what the clean-room reference says, on every development
passage, both definition versions and both supported key profiles, before any consumer relies on it.

**Why this priority**: AC05; without parity the native oracle is a new, unreviewed reference.

**Independent Test**: CTest `oracle.theory_parity` runs both programs on every development passage and compares.

**Acceptance Scenarios**:

1. **Given** the 415 version 1 development passages (definitions 1 and 2) and the 158 version 2 development passages
   (definitions 2), **When** both programs run `check` with profiles `kk` and `temperley` (1,976 runs each), **Then** the outputs are byte-identical, or differ only in the correlation
   fields named in the predeclared fallback (key `score`, `margin`, runner-up `score`) by at most relative 1e-12, and
   the test reports the count of byte-identical runs and fallback runs separately.
2. **Given** the committed development manifests (version 1 and version 2), **When** the parity test starts, **Then** it checks the passage set
   against the manifest's sha256 list first and refuses (fails) on a missing, extra or changed file.
3. **Given** the frozen file list of the Python reference (its protocol), **When** the parity test starts, **Then** it
   requires the reference files to match the frozen list, so parity is measured against the frozen reference only.
4. **Given** the mutation groups (the four `--plant` switches of MG-1049), **When** the parity test runs each against
   the reference on the development set, **Then** each switch produces at least one disagreement (parity is not
   vacuous), and the test names the count per switch.
5. **Given** the passages the Python reference rejects (if any) **When** both run, **Then** both exit with the same
   code and the same first stderr line.

---

### User Story 2 - Product check test uses the native oracle (Priority: P1)

The product theory check test must be able to compare the product checkers with the native oracle instead of the
Python reference, so the product test no longer needs Python.

**Why this priority**: AC06, first consumer; removes the Python requirement from a core test.

**Independent Test**: `core.r6_theory_voice_checkers` passes with the oracle switch pointing at `mg_oracle_theory`.

**Acceptance Scenarios**:

1. **Given** the test program, **When** it is given `--oracle <path of mg_oracle_theory>`, **Then** it calls that
   executable's `check` command as the black-box oracle and prints `oracle=ran` with the same comparison rule as before.
2. **Given** both `--oracle` and the Python options, **When** the test runs, **Then** the native oracle is used and the
   output says which oracle ran (`oracle=native` or `oracle=python`).
3. **Given** an oracle path that does not exist or exits non-zero, **When** the test runs, **Then** it fails naming the
   oracle error (no silent skip).
4. **Given** the CMake registration, **When** the oracle target exists, **Then** the test passes `--oracle` and no
   longer requires Python; without the target it keeps the Python options.

---

### User Story 3 - E51/E52 boundary on synthetic replay (Priority: P2)

The E51/E52 entries need a tested boundary that calls the oracle as a separate program, so the call-site switch after
the run window is a small, already-tested change.

**Why this priority**: AC06 for the entries; the switch itself waits for the run window.

**Independent Test**: CTest `oracle.theory_entry_boundary` runs the boundary on synthetic replay passages.

**Acceptance Scenarios**:

1. **Given** synthetic replay passages (hand-built notes files, no experiment output, never the holdout), **When** the
   boundary calls `mg_oracle_theory check` as a separate process for each, **Then** it collects the same per-passage
   findings the entries' in-process call produces from the Python reference for those passages.
2. **Given** the oracle exits non-zero or prints invalid JSON for one passage, **When** the boundary runs, **Then** the
   failure propagates: the boundary exits non-zero naming the passage and the oracle error (no partial success).
3. **Given** the oracle target, **When** the independence guard runs, **Then** the oracle links no product library
   (product link denied), proven by the guard's planted product-link case.
4. **Given** the crosswalk rows for E51/E52 (`pending`, successor F34), **When** this feature lands, **Then** the rows
   name the new retained tests, and a note states the call-site switch is deferred to after the run window.

### Edge Cases

- A development passage that the reference processes but the native oracle refuses (or the reverse): a parity failure
  naming the passage, version and profile.
- Floating output that differs only in the last digit of a correlation: allowed only in the fallback fields, counted
  and reported; anywhere else a failure.
- Profile `as`: not part of parity (retired by MG-1049); the parity grid has no `as` column.
- No Python on the machine: `oracle.theory_parity` cannot run and fails with a clear message (it is a parity test; it
  is not skipped silently); `core.r6_theory_voice_checkers` and `oracle.theory_entry_boundary` do not need Python.
- The run window: no file under `scripts/experiments/e51|e52` changes in this feature.

## Requirements *(mandatory)*

### Acceptance-to-test map

| Acceptance | Test (CTest) |
|---|---|
| R8F34-AC05 parity (all passages, both versions, both profiles, frozen list, mutations) | `oracle.theory_parity` |
| R8F34-AC06 product consumer | `core.r6_theory_voice_checkers` (with `--oracle`) |
| R8F34-AC06 entry boundary (separate executable, failure propagation) | `oracle.theory_entry_boundary` |
| R8F34-AC06 product link denied | `governance.oracle_independence` |

### Functional Requirements

- **FR-001**: A parity test runs the native oracle and the Python reference (each through its `check` command, one
  process per run) on the parity grid of the Clarifications (1,976 runs) and compares their standard output byte for byte (for
  runs either program rejects, FR-005 compares exit code and first stderr line instead).
- **FR-002**: The only allowed difference is the predeclared fallback: the key `score`, `margin` and runner-up
  `score` values may differ by at most relative 1e-12; every such run is counted and reported; any other difference
  fails the test naming passage, version, profile and the first differing field.
- **FR-003**: Before comparing, the parity test checks the development passages against the committed manifest's sha256
  list and the reference files against the reference's frozen list; a mismatch fails the test.
- **FR-004**: The parity test runs each of the four MG-1049 mutation switches against the reference on the development
  set and fails if any switch produces no disagreement.
- **FR-005**: Exit codes and the first stderr line agree for passages either program rejects.
- **FR-006**: The product theory check test accepts `--oracle <executable>` and then uses that executable's `check`
  command as the oracle; it reports which oracle ran; an oracle error fails the test.
- **FR-007**: The product check test's registration passes `--oracle` when the oracle target is built and no longer
  requires Python in that case.
- **FR-008**: A boundary test calls the oracle as a separate process on 6 synthetic replay passages (3 shaped as E51
  passages, 3 as E52), compares the per-passage findings with the expected findings written by hand for them, and propagates any oracle failure as a
  non-zero exit naming the passage.
- **FR-009**: The oracle links no product library and includes no product header; the independence guard proves it
  (`mg_oracle_theory` in its real list; the existing planted product-link case shows the rule fires).
- **FR-010**: The two E51/E52 `pending` rows of the retained-invariant map
  (`tests/evidence/entries/minv/invariants.tsv`) become kind `native-new` naming `oracle.theory_entry_boundary`, with
  the successor note "call-site switch after the run window"; the entries crosswalk (`entries.tsv`) is not edited; the
  map's own check and self-test stay green.
- **FR-011**: No file under `src/`, `include/`, `scripts/experiments/` (including the Python reference) or
  `tests/r6/theory/fixtures/` changes; the Python reference is not deleted.
- **FR-012**: Parity, boundary and consumer tests read committed files only; they never read experiment outputs,
  `out/` or the holdout.
- **FR-013**: Every parity difference beyond FR-002's fallback MUST be logged as a divergence row with a proposed class
  (oracle port defect, Python reference defect, product defect, spec ambiguity) for research's ruling; the oracle,
  goldens and tolerances are never changed silently, and an oracle defect is fixed only under a dated deviation entry
  with the grid rerun (research protocol review T4).
- **FR-014**: The parity log header and the oracle protocol MUST state that the development passages come from the
  product fixture generator (known shared input, T6) and that parity shows port fidelity, not correctness, naming the
  reference protocol's frozen file list (T9).

### Key Entities

- **Parity grid**: passage x definitions version x profile; each cell records identical, fallback (with the largest
  relative difference) or failure.
- **Synthetic replay passage**: a hand-built notes file with written expected findings, standing in for an entry's
  passage.
- **Crosswalk row**: entry, boundary, status, retained test, successor.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1,976 of 1,976 parity runs agree (byte-identical or within the fallback), with the fallback count
  reported; target 0 fallback runs.
- **SC-002**: 4 of 4 mutation switches disagree with the reference on at least one passage.
- **SC-003**: The product check test passes with the native oracle and without Python.
- **SC-004**: The boundary test matches 6 of 6 synthetic replay passages and detects 2 of 2 planted oracle failures
  (bad exit, invalid JSON).
- **SC-005**: No diff under the folders listed in FR-011; the parity test finishes within 1,800 s and the others
  within 300 s (no timing is
  measured while experiment runs use the machine).

## Assumptions

- MG-1049 is done in the branch (oracle, goldens, mutation switches) before implement; MG-1015's crosswalk is merged.
- Shared files: tests/governance/CMakeLists.txt (S11, after MG-1048) is expected not to change, since the new tests are
  registered beside the oracle; `invariants.tsv` (S8, after MG-1016) changes in two rows only; MG-1049's
  `tests/oracles/theory/Register.cmake` and `main.cpp` gain the two tests and a test-only `compare-number` subcommand,
  edited only after MG-1049 is done. None of these makes MG-1050 wait beyond MG-1049.
- The dev passages are produced by the product fixture generator; research ruled this a known shared input (protocol
  review 2026-12-09, T6), disclosed per FR-014.
- The entry call-site switch, and retiring the Python reference, are later decisions (after the run window and after
  research's retirement ruling).
- Builds and tests only through the token wrappers, below normal priority, -j 8 builds and -j 4 tests.
