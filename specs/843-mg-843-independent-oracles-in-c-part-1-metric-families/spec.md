# Feature Specification: Independent oracles in C++, part 1: metric families and the independence rule

**Feature Branch**: `feat/mg-843-oracles-part1`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-843 (R6-267). Independent oracles in C++, part 1: metric families and the independence rule. Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: the metric oracle stays independent of the product and is C++. Acceptance: the C++ metric-family oracle gives the same values (to the tolerance the Python oracle used) on every case of its tests; a planted mg_core link on an oracle target fails governance.oracle_independence; existing oracle test names pass; tests named here pass. Failure that must be detectable: an oracle value differs beyond tolerance, or an oracle links product code unnoticed."

## Context

The metric-family oracle is a second, separate computation of the round-2 metric families (pitch, interval,
harmony, voice, tension, rhythm, groove, texture, form, development, expressive, audio, diversity, adherence and
localization) from the notes, sections, chords and samples the product exports. It runs as the CTest check
`oracle.metric_families` and fails whenever a product metric value disagrees with the oracle's own value. Its value
comes entirely from sharing nothing with the product: if it reused product metric code, it would check the product
against itself. Today the oracle is a 1,517-line Python script. The owner's portable-tooling rule (Round 6
amendment, theme T34) moves repository checks and tools to standard C++20 with CMake and CTest. This feature moves
the metric-family oracle to C++ while keeping it independent, and adds a governance check that proves the
independence mechanically.

## Clarifications

### Session 2026-12-04

- Q: Why not reuse mg_core's metric code? → A: That would make the oracle check the product against itself (FR-002, FR-005: the oracle shares no library, header or code with the product).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The metric oracle runs as C++ and still catches every metric disagreement (Priority: P1)

A developer or agent changes metric code and runs the Release test suite. The `oracle.metric_families` check
recomputes every covered metric value from the exported fixture data with the C++ oracle and reports each value
that differs from the product beyond the tolerance the Python oracle used. No Python is needed for this check.

**Why this priority**: The oracle is the independent guard on more than a hundred metric values; it must keep
working with the same strength after the language change.

**Independent Test**: Run `ctest --preset windows-msvc-release -R "^oracle\.metric_families$"` and
`governance.r6_oracle_metric_family_parity`.

**Acceptance Scenarios**:

1. **Given** the current tree and its seven reference fixtures, **When** `oracle.metric_families` runs, **Then** it
   checks the same number of values over the same fixtures as the Python oracle did on the same tree (recorded in
   the parity evidence), reports 0 mismatches and passes.
2. **Given** the C++ oracle and the Python oracle run side by side on the same tree before the Python file is
   deleted, **When** both finish, **Then** both exit 0 with the same summary counts (values checked, fixtures,
   mismatches) and no defect lines, and both verdicts are recorded in the parity evidence.
3. **Given** a planted product value that differs from the oracle's value by more than the tolerance (for example a
   pitch metric raised by 1e-6 on one fixture), **When** the oracle compares it, **Then** it prints a defect line
   naming the fixture and metric id, reports 1 mismatch and exits non-zero; the Python oracle given the same planted
   value reports the same defect and verdict (recorded in the parity evidence).
4. **Given** a planted product value that differs from the oracle's value by less than the tolerance (1e-12),
   **When** the oracle compares it, **Then** it reports 0 mismatches and exits 0.
5. **Given** a planted product value marked unknown where the oracle computes a known value (or the reverse),
   **When** the oracle compares it, **Then** it reports a defect line and exits non-zero.

---

### User Story 2 - An oracle that links product code is caught (Priority: P1)

A maintainer (or a later feature) accidentally gives an oracle target a link to a product library or a product
include directory. The governance check `governance.oracle_independence` fails and names the target and the
offending library or include path, so the oracle cannot silently become a copy of the product.

**Why this priority**: Without this rule the oracle's independence is only a convention; the failure mode
"an oracle links product code unnoticed" must be detectable.

**Independent Test**: Run `ctest --preset windows-msvc-release -R "^governance\.oracle_independence$"`.

**Acceptance Scenarios**:

1. **Given** the registered oracle targets of the build, **When** `governance.oracle_independence` runs, **Then** it
   reads each target's link libraries and include directories from the build-generated list, finds no product
   library (`mg_*`), no product include directory (`include/midigenesis` or a directory that provides the
   `midigenesis/` headers) and no product header include in the oracle sources, and passes.
2. **Given** a planted oracle target that links `mg_core` (registered with the same mechanism as real oracles but
   never built), **When** the independence check runs on the planted list, **Then** it reports a defect naming the
   planted target and `mg_core` and exits non-zero; `governance.oracle_independence` passes only when this planted
   case is detected.
3. **Given** a planted oracle target whose include directories contain the product include path, **When** the check
   runs on it, **Then** it reports the include defect and exits non-zero.
4. **Given** an empty list of registered oracle targets, **When** the check runs, **Then** it fails (an empty list
   would prove nothing).

---

### User Story 3 - Test names and coverage stay stable through the move (Priority: P2)

The lead merges the feature and runs the batch gate. The set of CTest names is exactly the previous set plus the
two tests named here; `oracle.metric_families` keeps its name and passes; the Python file is deleted in the same
commit that switches the CTest registration to C++.

**Why this priority**: Gates, the ledger and evidence refer to test names; a silent rename would break traceability.

**Independent Test**: Compare `ctest --preset windows-msvc-release -N` before and after (diff recorded).

**Acceptance Scenarios**:

1. **Given** the test list before the change, **When** the list is taken after the change, **Then** the only
   differences are the added `governance.oracle_independence` and `governance.r6_oracle_metric_family_parity`, and
   the diff is recorded in the evidence.
2. **Given** the commit that switches `oracle.metric_families` to the C++ oracle, **When** it is inspected, **Then**
   the Python oracle file is removed in that same commit and no CTest registration or harness still runs it.

### Edge Cases

- A fixture with no notes (`empty`), only drums (`drums_only`) or a single note: metrics that cannot be computed
  must be expected as unknown, and an unknown/known disagreement is a defect.
- Audio clips that are silent, too short for one analysis block, or full-scale: closed-form expectations hold with
  their own tolerances, as in the Python oracle.
- A product tool that fails or prints unparsable output: the oracle run fails (non-zero) with a message naming the
  step; it never reports a pass.
- A product metric missing from the product output: reported as a defect.
- A fixture list given explicitly: only those fixtures are dumped; diversity checks run only when every reference
  fixture is present (as before).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The metric-family oracle MUST be a C++20 program that recomputes every metric family the Python oracle
  covered (pitch, interval, harmony.ext, voice, tension, rhythm.ext, groove, texture, form, development, expressive,
  audio, diversity, adherence, localization) from the product's exported data alone, with the same documented
  formulas and the same comparison tolerances (absolute 1e-9 for note metrics and localization, 1e-9 x max(1, |value|) for
  audio, 1e-12 for diversity and localization deviations, the closed-form audio tolerances).
- **FR-002**: The oracle MUST NOT link any product library, use any product include directory, include any product
  header or copy product code; it uses only the C++ standard library.
- **FR-003**: `oracle.metric_families` MUST keep its name, run the C++ oracle, print the summary line
  `metric_family_oracle: <N> values checked over <F> fixtures, <M> mismatches`, pass only with 0 mismatches, and need
  no Python. The oracle exits 0 with no mismatch, 1 with at least one mismatch and 2 on a usage error or
  unreadable input; no new product diagnostic codes are added.
- **FR-004**: Every defect MUST be printed as one line naming the case (fixture, clip or check) and the metric or
  item, with the oracle and product values.
- **FR-005**: `governance.oracle_independence` MUST read, from a list generated by the build configuration, every
  registered oracle target's link libraries and include directories and fail on any `mg_*` library, any
  `include/midigenesis` path or a directory providing `midigenesis/` headers, any oracle source that includes a
  `midigenesis/` header, and an empty target list; it MUST also prove, on a planted target linking `mg_core`, that the
  defect is detected.
- **FR-006**: `governance.r6_oracle_metric_family_parity` MUST check that the C++ oracle checks the recorded number
  of values over the recorded fixtures with 0 mismatches, detects a planted beyond-tolerance difference and an
  unknown/known flip, accepts a planted within-tolerance difference, and fails (exit 2) on an unreadable or missing
  product output.
- **FR-007**: Before the Python oracle is deleted, both oracles MUST be run side by side on the current tree and on
  every planted negative case, and both verdicts (exit code and defect lines) recorded in
  `.autonomy/evidence/MG-843/parity.md`; the deletion and the CTest switch MUST happen in one commit.
- **FR-008**: The CTest name list MUST be unchanged apart from the two added tests; the diff is recorded in the
  evidence.
- **FR-009**: The new code and its build and test scripts MUST be portable: standard C++20, CMake and CTest only; no
  Windows-only headers or calls, no `cmd` or `powershell`; running programs, logs and hashes through CMake and
  CTest; offline, no download, Qt-free, and no product source change. Evidence files hold only commands,
  exit codes, counts, defect lines, hashes and revisions: no credentials, tokens or private data.
- **FR-010**: Any oracle step that cannot run (tool failure, unreadable output) MUST fail the test with a message
  naming the step; it never counts as a pass.

### Key Entities

- **Oracle target**: a build target that independently recomputes product results; registered for the independence
  check with its link libraries, include directories and source files.
- **Oracle target list**: build-generated file with one record per registered oracle target.
- **Fixture dump**: the product's exported notes, sections, chords, meters, tempos, key changes, metadata and metric
  values of one reference fixture.
- **Parity record**: `.autonomy/evidence/MG-843/parity.md`, the side-by-side verdicts of the Python and C++ oracles.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the current tree the C++ oracle checks exactly as many values over the same 7 fixtures as the Python
  oracle (both counts recorded) with 0 mismatches.
- **SC-002**: 100% of the planted negative cases (beyond-tolerance value, unknown/known flip, planted `mg_core` link,
  planted product include path, empty target list) are detected; the within-tolerance case is accepted.
- **SC-003**: The CTest name list differs from the previous list by exactly the 2 added names.
- **SC-004**: 0 Python files remain on the metric-family oracle path (`tests/oracles/metric_family_oracle.py` deleted,
  no harness invoking it).
- **SC-005**: `governance.oracle_independence`, `governance.r6_oracle_metric_family_parity` and
  `oracle.metric_families` pass in the Release suite.

## Assumptions

- No harness under `tests/scripts/` drives the metric-family oracle (the scripts inventory lists none), so there is no
  harness to fold in; the oracle's own negative coverage is new and lives in the parity test.
- The product side keeps exporting fixture data through its existing test tool; the oracle only reads that output.
- Product metric descriptions that cite the oracle's file path are product text and stay unchanged in this feature
  (no product source change); the path note is listed as a known issue for a later documentation pass.
- Offline only, zero outbound connections, 0 USD; no provider is contacted.
