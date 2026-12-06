# Feature Specification: Manuscript drift check

**Feature Branch**: `feat/mg-800-824-paper-pipeline`

**Created**: 2026-12-06

**Status**: Draft (pre-built on fixture manuscripts; the real manuscript has no markers yet)

**Input**: MG-824 (R6-083); kind build; cost offline; theme T17; informs paper reason C20-R3 (moves no claim reason).
Behaviour: a number in the paper cannot silently drift from its result (Nuijten et al. 2015,
doi:10.3758/s13428-015-0664-2; Gentleman and Temple Lang 2007, doi:10.1198/106186007X178663). The former E27 study is
an acceptance test here.

## Divergence note

The real manuscript (docs/lab/paper/manuscript.md) carries no markers yet and no Round 6 table is rendered from
results of record (MG-826). The check and its tests run on fixture manuscripts built at test time from a read-only copy
of the real manuscript with synthetic fragments (rendered by the MG-821 renderer from its synthetic scenario) pasted
into a marked results section.

## Clarifications

### Session 2026-12-06

Recorded from docs/lab/round6/prompts.md#r6-083 step 2 (no question asked).

- Q: Does the real manuscript have markers yet? → A: Not until the research lead adds them; until then the check reports coverage 0 and passes with a warning, and the acceptance tests use fixture manuscripts (US3-2, SC-003).
- Q: Numerals in prose? → A: Only inside sections marked as results; years, section numbers and citation numbers outside them are ignored (FR-004).
- Q: Run where? → A: As a ctest (governance.r6_drift_*) and as a release step; never modifies the manuscript (FR-001, SC-004).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An unchanged paste passes (Priority: P1)

The research lead pastes the rendered fragments and inline numbers into the manuscript and runs the check against the
freshly rendered tables folder. When nothing differs the outcome is `clean`.

**Why this priority**: an unchanged manuscript that fails would make the check useless.

**Independent Test**: `governance.r6_drift_clean`.

**Acceptance Scenarios**:

1. **Given** a fixture manuscript with every fragment and inline number pasted unchanged, **When** the check runs,
   **Then** the outcome is `clean`, exit 0, marker coverage 100% of the numerals in results sections.
2. **Given** the same manuscript saved with CRLF line endings or trailing spaces, **When** the check runs, **Then** the
   outcome is still `clean`.
3. **Given** any run, **When** it ends, **Then** the manuscript bytes are unchanged.

### User Story 2 - Planted edits are caught at the right place (Priority: P1)

**Independent Test**: `governance.r6_drift_planted` (the former E27 study).

**Acceptance Scenarios**:

1. **Given** 8 edit classes (digit change, rounding beyond the declared precision, interval bound change, sign flip,
   outcome word change, row swap, n change, unmarked hand-typed number in a results section) each planted at 40 seeded
   positions (one edit per manuscript), **When** the check runs on each, **Then** the outcome is `drift` and every
   edit is reported with its manuscript line and its marker id (or as unmarked for the hand-typed number).
2. **Given** 4 benign classes (whitespace, reflow of prose, prose added outside markers, identical re-paste of a
   fragment) each at 40 seeded positions, **When** the check runs on each, **Then** the outcome is `clean` (no alarm).
3. **Given** the same seeds, **When** the study runs twice, **Then** its report equals the committed golden report.

### User Story 3 - Hand-typed numbers and coverage (Priority: P2)

**Independent Test**: `governance.r6_drift_unmarked`.

**Acceptance Scenarios**:

1. **Given** a results section with numerals outside any marker, **When** the check runs, **Then** each is reported as
   `unmarked` with its line and the coverage (marked numbers / numbers in results sections) is below 100%.
2. **Given** the real manuscript (no markers), **When** the check runs, **Then** the outcome is `clean` with coverage 0
   and a warning that no marker was found.
3. **Given** a manuscript naming a table or number that has no rendered fragment, **When** the check runs, **Then** it
   exits 3; bad arguments exit 2.

### Edge Cases

- A table region with no closing marker: reported as drift at the opening marker line (`unclosed`).
- The same fragment pasted twice: each copy is compared.
- Numerals outside results sections (years, section numbers, citation numbers): never flagged.
- Numerals inside HTML comments (the markers themselves): never flagged.
- A results section with no closing marker runs to the next heading line.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Command `python -I scripts/experiments/evidence.py drift-check --manuscript FILE --tables DIR` (defaults:
  docs/lab/paper/manuscript.md and docs/lab/engineering/rounds/round6/evidence-release/tables/). It never writes the
  manuscript or the tables.
- **FR-002**: Table regions: every `<!-- r6:table <id> ... -->` ... `<!-- /r6:table <id> -->` region (marker lines
  included) is compared with `<DIR>/<id>.md` after normalising line endings to LF and removing trailing spaces from each
  line; the first differing line is reported with its manuscript line number, the marker id, the manuscript line and
  the rendered line.
- **FR-003**: Inline numbers: every `<!-- r6:num E-NN/<field> -->value` is compared with the value of the same id in
  `<DIR>/numbers.md`; the manuscript value is the token right after the marker (an interval `[...]`, `< 0.001`, a signed
  decimal number, a word or `-`); a different token is drift with line, marker id and both values.
- **FR-004**: Results sections run from `<!-- r6:results-section -->` to `<!-- /r6:results-section -->` (or the next
  heading line). Inside them, every numeral outside a table region, an inline-number value and an HTML comment is
  reported as `unmarked` drift with its line. Numerals elsewhere are ignored.
- **FR-005**: Coverage: marked numbers (numerals inside table regions and inline values within results sections) divided
  by all numerals in results sections, the ratio rounded to 4 decimal places; 0 when there are none, reported with a warning when the manuscript has no marker.
- **FR-006**: Outcomes `clean` and `drift` both exit 0 (the verdict is in the JSON `outcome` on stdout, with every drift
  item and the coverage). Exit 2 usage, exit 3 a missing manuscript, tables folder or fragment (a referenced table id or
  number id that the tables folder does not hold). No other code.
- **FR-007**: The planted study (former E27): 8 edit classes and 4 benign classes at 40 seeded positions each, its
  report (detections per class, false alarms per benign class, misplaced reports) committed as
  tests/r6/paper/drift/report-golden.json.
- **FR-008**: Offline only: no provider, no network, 0 USD; never modifies docs/lab/paper/.

### Key Entities

- **Region**: kind (table or number), marker id, manuscript lines.
- **Drift item**: kind (`table`, `number`, `unmarked`, `unclosed`), line, marker id, manuscript value, rendered value.
- **Report**: outcome, drift items, coverage {marked, total, ratio}, warnings, counts of regions checked.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of the 320 planted edits are reported at the right line with the right marker (or as unmarked).
- **SC-002**: 0 alarms on the 160 benign edits and on the unchanged fixture manuscript.
- **SC-003**: The real manuscript passes with coverage 0 and a warning until the research lead adds markers.
- **SC-004**: 0 bytes of the manuscript changed by any run.
- **SC-005**: The whole planted study (480 manuscripts) finishes in under 60 s on the build machine.

## Assumptions

- The tables folder is rendered fresh (MG-821 `tables`) before the check; MG-826 wires both into the release.
- Positions are drawn from a seeded stream over the candidate places of each class; a class with fewer candidate places
  than 40 reuses places with different edits.
