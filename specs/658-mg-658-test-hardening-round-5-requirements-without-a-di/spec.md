# Feature Specification: Test hardening for Round 5 requirements without a direct test

**Feature Branch**: `feat/mg-658-test-hardening`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-658 (R6-251) Test hardening: Round 5 requirements without a direct test. Why: theme T32 (Claims-code alignment); informs paper reasons C20-R1, C03-R2 (inventory.md; moves no claim reason). Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence. Behaviour: Round 5 requirements that had only indirect or no tests get a direct test that fails when the behaviour breaks. Acceptance scenarios: each named test is registered in ctest, fails once on a planted defect of the behaviour it guards (recorded in the evidence) and passes on main; no product behaviour changes; tests named here pass. Failure that must be detectable: A named test still passes with its planted defect in place."

## Background

The Round 5 traceability audit (RP-173, `docs/lab/eng-support/r5-traceability.md`, audited commit `b6f72f14`) found Round 5
requirements that are met by the product but that no test asserts directly. A paper claim or an experiment that leans
on such a requirement has no test that would turn red if the behaviour broke. This feature adds the missing direct
tests. It changes no product behaviour. Two items of the audit (T1 resume-commits-once and T6 reconcile without side
effects) are taken by engineering as a Round 5 chore and are out of scope here.

## Clarifications

### Session 2026-12-04

- Q: Why are these tests not added in Round 5? → A: Round 5 scope is frozen (owner, 2026-12-04); tests 1 and 6 of RP-173 go in as a Round 5 chore, this feature covers the rest.
- Q: How is a test shown to be direct? → A: Each test fails on a planted defect once; the planted diff and the failing output are kept in the evidence file.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Determinism requirements have direct tests (Priority: P1)

The lead and experiment runners rely on two Round 5 determinism promises: the shared lead rule (MG-621 FR-020: applying
it twice adds nothing the second time, and it is deterministic) and the scripted journey records (MG-641 FR-006: no
time stamps, random identifiers or absolute paths; SC-005: regenerating the oracles twice gives byte-identical files).
Each gets a test that turns red when the promise breaks.

**Why this priority**: Both are tier 1 rows of the audit (determinism behind paper claims) with no assertion today.

**Independent Test**: Run `core.lead_rule_idempotent` and `governance.round5_journey_record_hygiene`.

**Acceptance Scenarios**:

1. **Given** a fixture plan with lead tracks that carry no chord_snap value, **When** the lead rule is applied once and
   then again to its result, **Then** the first application reports at least one addition, the second reports none,
   and the canonical plan text after the second application equals the text after the first.
2. **Given** the same fixture plan and the same seed, **When** the rule is applied and the plan compiled to MIDI in two
   independent runs, **Then** both runs report the same additions and produce MIDI files with equal SHA-256.
3. **Given** the committed Round 5 journey oracles, **When** `governance.round5_journey_record_hygiene` scans them,
   **Then** no record contains an ISO-8601 date-time, a drive-letter, `Users` or `/home/` path, or a UUID-shaped
   identifier.
4. **Given** the journey programs, **When** the oracles are regenerated twice into two empty temporary directories,
   **Then** every regenerated file of the first run is byte-identical to the same file of the second run and to the
   committed oracle.
5. **Given** a planted defect (a lead rule that adds chord_snap again on the second application; an oracle record
   holding a wall-clock time stamp), **When** the matching test runs, **Then** it fails and names the broken check.

---

### User Story 2 - Mock judges are labelled mock in every output (Priority: P1)

Anyone reading a judge result must see that a mock judge is a mock (MG-631 FR-012). The test runs every mock judge kind
over the fixed judge set and checks the mock label in each output form the core produces: each pair decision, each
stored judge result, the judge history, each flip-statistics row and the flip report; and that an aggregate never
counts a mock verdict as real.

**Why this priority**: "Mocks never count as real models" is a constitution rule and a tier 1 row; today only indirect.

**Independent Test**: Run `core.judge_mock_label_everywhere`.

**Acceptance Scenarios**:

1. **Given** each deterministic mock judge kind and the fixed judge set, **When** the set is judged on an in-memory
   workspace, **Then** every pair decision, every stored judge result, every history entry, every flip-statistics row
   and every flip report row carries mock = true and the report marks no mock row as nondeterministic (real).
2. **Given** recorded synthetic verdicts labelled mock, **When** their decisions are aggregated, **Then** every row is
   labelled mock and the number of rows counted as real is 0.
3. **Given** a mix of mock and non-mock decisions under one provider label, **When** they are aggregated, **Then** the
   row is non-mock (a mock never upgrades a row to real and a real decision never hides behind a mock row) and a pure
   mock row stays mock.
4. **Given** a planted defect that drops the mock label from one output form, **When** the test runs, **Then** it fails
   and names that form.

---

### User Story 3 - Paper metrics have known-answer tests (Priority: P2)

The paper may cite `longform.theme_recurrence` (MG-615 FR-005/FR-006) and the expressive and groove descriptor
families. Each gets known-answer cases computed by hand, so a change to a formula turns a test red.

**Why this priority**: Metric values back paper statements; without known answers a formula change goes unnoticed.

**Independent Test**: Run `core.theme_recurrence_known_answers`, `core.r6_metric_expressive_known_answers` and
`core.r6_metric_groove_known_answers`.

**Acceptance Scenarios**:

1. **Given** a composition without motifs, one without sections, and one whose notes carry no recorded motif tag,
   **When** theme recurrence is computed, **Then** it is unknown with the documented reason in each case.
2. **Given** hand-built compositions with no recurrence of the main theme (one section of four), exact recurrence and
   transposed recurrence (notes of the motif tagged but transposed), **When** theme recurrence is computed, **Then** the
   value equals the hand-computed share of sections and the explanation names the main theme; on a tie between two
   motifs the first recorded motif is named; a note starting exactly at the next section's first tick is not counted
   in the earlier section.
3. **Given** hand-computed expressive fixtures, **When** the six expressive descriptors are computed, **Then** each
   raw value equals the hand-computed value within 1e-9, and each documented unknown case is unknown.
4. **Given** hand-computed groove fixtures, **When** the five groove descriptors are computed, **Then** each raw value
   equals the hand-computed value within 1e-9, and each documented unknown case is unknown.
5. **Given** a planted defect in a metric formula (tie-break, tolerance or clamp changed), **When** the matching test
   runs, **Then** it fails and names the case and the metric.

---

### User Story 4 - The MCP register planner enforces its input bounds (Priority: P2)

MCP clients may send any input to the `mgl.registers` tool (MG-638 FR-009: MGL source of 1 to 262144 characters, 1 to
3 seeds, each 0..2147483647). Out-of-bound input must be refused with the registry's documented invalid-arguments
error and never reach the planner.

**Why this priority**: Bounded MCP input is a tier 1 safety rule; the bound itself is not asserted today.

**Independent Test**: Run `unit.mcp_mgl_registers_bounds`.

**Acceptance Scenarios**:

1. **Given** an empty source, a source of 262145 characters, zero seeds, four seeds, a seed of -1 or a seed of
   2147483648, **When** `mgl.registers` is called, **Then** the call is an error whose text starts with
   `mcp.tool.invalid_arguments` and names the offending field.
2. **Given** a valid plan padded to exactly 262144 characters and one seed of 0 or 2147483647, **When** `mgl.registers`
   is called, **Then** the call is not an error and its output conforms to the declared output schema.
3. **Given** a planted defect that raises the declared source limit, **When** the test runs, **Then** it fails on the
   over-limit case.

---

### Edge Cases

- A defect that the planted change does not reach (for example the CLI text form of the judge report, already pinned by
  `cli.judge_flip_mock`) is named in the plan rather than silently claimed.
- The process journey (`cli_album_process`) needs the Qt workspace executable; where that executable is not built, the
  hygiene test regenerates the five in-process journeys and says that the process journey was skipped.
- Floating-point known answers are compared with an absolute tolerance of 1e-9, never by exact equality of decimals
  printed with rounding.
- A planted defect is never committed: the product source on the branch equals main.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The seven named tests MUST be registered in CTest with exactly these names: `core.lead_rule_idempotent`,
  `governance.round5_journey_record_hygiene`, `core.judge_mock_label_everywhere`, `core.theme_recurrence_known_answers`,
  `unit.mcp_mgl_registers_bounds`, `core.r6_metric_expressive_known_answers`, `core.r6_metric_groove_known_answers`.
- **FR-002**: `core.lead_rule_idempotent` MUST assert MG-621 FR-020: a second application of the lead rule adds nothing
  and leaves canonical-identical text; two runs with the same plan and seed report the same additions and give MIDI with
  equal SHA-256.
- **FR-003**: `governance.round5_journey_record_hygiene` MUST assert MG-641 FR-006 (no ISO-8601 date-time, no absolute
  path, no UUID-shaped identifier in any committed journey oracle) and SC-005 (two regenerations byte-identical to each
  other and to the committed oracles), and MUST include a self-test showing that each of the three patterns and a
  regeneration mismatch are detected.
- **FR-004**: `core.judge_mock_label_everywhere` MUST assert MG-631 FR-012 over every mock judge kind and the recorded
  synthetic verdicts in each core output form listed in User Story 2, and that the count of rows reported as real is 0.
- **FR-005**: `core.theme_recurrence_known_answers` MUST assert MG-615 FR-005 (three unknown cases with their reasons)
  and FR-006 (hand-computed values for no, exact and transposed recurrence, main-theme naming, tie-break and the section
  boundary rule).
- **FR-006**: `unit.mcp_mgl_registers_bounds` MUST assert MG-638 FR-009 bounds of `mgl.registers` at both edges of each
  bound (accepted at the limit, refused one past it) with the registry's `mcp.tool.invalid_arguments` error.
- **FR-007**: `core.r6_metric_expressive_known_answers` and `core.r6_metric_groove_known_answers` MUST compare every
  descriptor of the expressive family (six) and the groove family (five) with hand-computed values on committed
  fixtures, including at least one documented unknown case per family, and each fixture MUST record how its expected
  value was computed.
- **FR-008**: Each named test MUST fail at least once with a planted defect of the behaviour it guards; the planted
  change (as a diff), the failing output and the passing output on the unchanged tree MUST be recorded in
  `.autonomy/evidence/MG-658/planted-defects.md`.
- **FR-009**: The feature MUST NOT change product source or product behaviour: only tests, test fixtures, test
  registration and feature documents change; planted defects are reverted before any commit.
- **FR-010**: Every new C++ test MUST be Qt-free and run in the Qt-free core build; every Python call MUST use
  `python -I`; no test opens a network connection, contacts a provider or spends money.
- **FR-011**: New tests MUST be registered in the matching per-area list `tests/<area>/CMakeLists.txt`, never in the
  top-level test list.
- **FR-012**: The feature MUST add no product diagnostic, exit code or result outcome: it is not an experiment and
  produces no `result.outcome`; test failures are reported by the test's own failing output and non-zero exit (see the
  named-tests contract).
- **FR-013**: Evidence files MUST hold no credentials, tokens or user-profile paths other than the build slot's own
  paths in command lines; logs are stored as produced by the offline tests (which contact no provider).

### Key Entities

- **Named test**: one of the seven CTest names, the Round 5 requirement ids it guards, and its pass line.
- **Planted defect**: a temporary, uncommitted change to the guarded behaviour, its diff, the test's failing output and
  the passing output after revert.
- **Known-answer fixture**: a hand-built input with its expected metric values and a written derivation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 7 of 7 named tests are listed by the test-count check and pass in the Release preset on the merged tree.
- **SC-002**: 7 of 7 named tests fail on their planted defect, each recorded with diff and failing output (0 tests
  still passing with their defect in place).
- **SC-003**: The product source differs from main in 0 files at the end of the feature.
- **SC-004**: The full Release test suite after the final merge of main shows no new failure.
- **SC-005**: The new C++ tests run in the Qt-free core configuration (verified by the lead's gate).

## Assumptions

- The RP-173 report is the authority for which requirements lack a direct test; T1 and T6 of its proposals are a Round 5
  chore taken by engineering and excluded here.
- The CLI text form of the flip report is already asserted with `mock=true` on every row by `cli.judge_flip_mock`; this
  feature covers the core output forms.
- Existing tests that guard related behaviour stay unchanged and green.
- Offline only, 0 USD, no provider and no network.
- "Hand-computed" means computed independently of the product code: by hand for the theme recurrence and lead rule
  cases, and by an independent re-implementation of the documented descriptor formulas for the expressive and groove
  families; each fixture records its derivation.
