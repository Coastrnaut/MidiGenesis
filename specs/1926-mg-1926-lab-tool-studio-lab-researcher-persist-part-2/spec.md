# Feature Specification: Metric oracle independence with a hand-checked planted value

**Feature Branch**: `feat/g-lab-2`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-1926 (lab tool, researcher: persist, part 2: metric oracle independence; source CAP-0381). AC-2: The
metric oracle links no product library, and one planted value is checked by hand. Test governance.oracle_independence
[fail: The oracle calls the product metric code.]

## Current state on main

`governance.oracle_independence` (MG-843) already proves the first half: the real oracle list, which contains
`mg_oracle_metric_family`, links no product library, include directory, header or shared constant, and 8 planted
targets that break the rule are each reported. What is missing is the second half: no planted input is run through the
metric oracle and compared with a value worked out by hand. Today the metric oracle is only compared with the product
(`oracle.metric_families`), so an oracle that copied the product's formula, mistakes included, would still agree.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A researcher can trust that the metric oracle is independent (Priority: P1)

A researcher who cites the metric oracle as an independent check sees one test that proves both facts: the oracle
shares no code with the product, and on a small planted song the oracle returns the value a person works out by hand.

**Why this priority**: it is the whole acceptance criterion.

**Independent Test**: run `governance.oracle_independence`; it passes and names the hand-checked value.

**Acceptance Scenarios**:

1. **Given** the real oracle list, **When** the test runs, **Then** the existing link and include checks pass as before.
2. **Given** a planted three-note song (C4 for 480 ticks, E4 for 480 ticks, G4 for 960 ticks, one melodic track),
   **When** the metric oracle computes its pitch family on it, **Then** `pitch.range_semitones` is 7 (67 - 60) and
   `pitch.class_entropy_weighted` is 1.5 bits (duration weights 1/4, 1/4, 1/2), and the test prints
   "hand-checked planted value: 2/2".
3. **Given** a planted wrong hand value in the test's own copy of the expectation, **When** the comparison runs,
   **Then** it is reported as a mismatch (the comparison is not a pass-through).

### Edge Cases

- The planted song file cannot be read: the oracle exits 2 naming the file; the test fails.
- The metric is unknown for the planted song: reported as a mismatch, never as a pass.

## Clarifications

### Session 2026-12-20

- Q: Which metric is "the planted value"? → A: `pitch.range_semitones` plus `pitch.class_entropy_weighted`: one exact
  integer and one computed value, both easy to work out on paper; the working is written beside the expectation.
- Q: Does this change any product metric or the locked CHART? → A: No. Only the test oracle and the test change; no
  product metric code, version or value moves (owner decision 325).
- Q: What is the oracle mode called and how does it fail? → A: `mg_oracle_metric_family hand <song.json>`; exit 0
  with the value lines, exit 2 naming the file when it cannot be read or parsed (the oracle's existing usage-error code).
- Q: Where do the planted song and its hand values live? → A: One file under tests/oracles/metric_family/hand/, holding
  the song, the expected values, the tolerance and the working, read only by this test.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The metric oracle MUST offer a mode (`hand <song.json>`, exit 2 on an unreadable file) that reads one planted song file and prints its family values, one
  "id<TAB>value" line each ("unknown" when not computable), using only its own code.
- **FR-002**: `governance.oracle_independence` MUST run that mode on the planted song and compare the named values with
  the hand-worked values in the same file (exact for integers, absolute 1e-12 otherwise).
- **FR-003**: The test MUST also feed a deliberately wrong expected value and require a mismatch report.
- **FR-004**: The test's pass line MUST name both halves: the link check and "hand-checked planted value: N/N".
- **FR-005**: The existing link and planted-target checks MUST be unchanged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The test passes with 2/2 hand-checked values and the wrong-value case reported.
- **SC-002**: The oracle target still has 0 independence defects.

## Assumptions

- The pitch family's definitions (range in semitones, duration-weighted pitch-class entropy in bits) are the oracle's
  own (tests/oracles/metric_family/families.cpp, MG-258).
