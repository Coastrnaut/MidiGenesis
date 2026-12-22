# Feature Specification: Name the offending item in failure reports (MG-1407, AC-2)

**Feature Branch**: `feat/r7-g049-mgl`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1407 (source CAP-0110, part 2: diagnostic report). Ledger AC-2: "Each failure report gives a stable
diagnostic code and the offending name separately from the case or run id, so the same fault in two runs reports the
same code and name. Test core.diagnostic.stable_id_and_name [fail: The code is built from the case id, so the same
fault gets different codes in different runs.]"

## Clarifications

### Session 2026-12-22

Autonomous run: each question was answered with the recommended option and recorded as a reversible lead decision.

- Q: Does the report change its version id when the two fields are added? → A: No; `code` and `name` are added fields of the same report (`midigenesis.mgl.grammar_fuzz.v1`), and a report without findings is byte-identical to today's (its recorded report hashes stay valid).
- Q: Which name does an exception, timeout, unbounded or round-trip finding give? → A: The derived construct (production) of the case it happened on; a whole-run harness exception names `harness`.
- Q: Does the studio `mgl fuzz` summary list (`finding_list`) change too? → A: Not in this feature: it is another slot's file; it is reported as a follow-up (add `code` and `name` beside `index`). The library report is the failure report of record.

## Scope

The failure report in scope is the MGL grammar fuzz report (`mgl fuzz`, the report of the MG-726 grammar fuzz
campaign): its findings list today gives a kind, a stage, the case number and a free-text detail. The offending item
(the diagnostic code, the mutation class, the stability variant or the derived construct) is only inside the detail
text, and nothing says which code stays the same between runs.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The same fault reads the same in two runs (Priority: P1)

A musician or researcher runs the grammar fuzz campaign twice with different seeds. The same planted fault in the plan
reader shows up at different case numbers. They want to see that it is the same fault: the same code and the same
offending name in both runs, with the case number given apart.

**Why this priority**: it is the whole of AC-2.

**Independent Test**: plant one fault (the reader fails on every case derived from one construct), run two seeds,
compare the code and name pairs of the findings.

**Acceptance Scenarios**:

1. **Given** a fault planted on one construct, **When** the campaign runs at seed A and at seed B, **Then** every
   finding of the fault in both runs has the code `mgl.fuzz.exception` and the name of that construct, and the set of
   (code, name) pairs is the same in both runs while the case numbers differ.
2. **Given** any finding, **When** the report is written, **Then** it carries `code` and `name` as their own fields
   beside `case`, and neither contains the case number or the seed.
3. **Given** a report writer that builds the code from the case number (the planted fault of the test), **When** the
   two runs are compared, **Then** the comparison reports a mismatch.

### Edge Cases

- A finding with no single offending item (a whole-run harness exception) names `harness` rather than leaving the
  name empty.
- A run with no findings writes the same report bytes as before.
- Several findings of the same fault in one run share one (code, name) pair; the case numbers tell them apart.
- The free-text `detail` stays as it is, so existing readers keep working.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every grammar fuzz finding MUST carry a stable `code`, `mgl.fuzz.<kind>` (kind: exception, timeout,
  unbounded, unsanitized, roundtrip, expectation, stability, disagreement), built from the kind only.
- **FR-002**: Every finding MUST carry the offending `name`, built only from what the fault is about: the diagnostic
  code for unsanitized and disagreement findings (an unsanitized finding about raw text, with no diagnostic code, names
  the case's production), the mutation class for expectation findings, the variant for
  stability findings, the derived construct (production) of the case for exception, timeout, unbounded and roundtrip
  findings, and `harness` for a whole-run harness exception.
- **FR-003**: `code` and `name` MUST never contain the case number or the run seed; the case number stays in `case`.
- **FR-004**: The report keeps `kind`, `stage`, `case` and `detail` unchanged; `code` and `name` are added fields of
  the same report version (an added field, so older readers are unaffected).
- **FR-005**: Test `core.diagnostic.stable_id_and_name` MUST exist, pass, and catch its planted fault (a code built
  from the case number).

### Key Entities

- **Failure finding**: kind, stage, case, detail, code (stable), name (offending item).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a fault planted on one construct, the (code, name) pairs of two runs at different seeds are equal
  (100% of the fault's findings), while at least one case number differs.
- **SC-002**: 100% of findings in a report have a non-empty code and name.
- **SC-003**: A report whose code includes the case number is caught by the comparison (planted fault, 1 of 1).

## Assumptions

- The grammar fuzz report is the failure report of the MGL plan and diagnostics artifact that lists faults by case;
  other reports already carry a stable code per diagnostic (MGL diagnostics give `code` and `location`).
- Offline, deterministic, Qt-free; no provider call.
