# Feature Specification: Six records of the engineering source register are corrected

**Feature Branch**: `feat/mg-3532-3535` (folder `specs/3535-mg-3535-source-register-corrections`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3535 (source RP-692). Records S170, S171, S172, S431, S453 and S971 of the engineering source register
state a status, check or limit that is no longer true. Each record gets the corrected field and the reason; no other
record changes.

## Clarifications

### Session 2026-12-18

- Q: How is "no other record changes" (AC-2) proved: a new registered test or a recorded comparison? → A: A recorded
  field-by-field comparison against the parent revision, kept in quickstart.md's Result (no new test; the change is
  one-time data, and a permanent test would freeze the register).
- Q: Is S429, the MG-407 record of the same Qt class, also corrected? → A: No; it is outside the six named records and
  already states research-only; S453 points to it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader trusts what each of the six records says (Priority: P1)

A maintainer or reviewer reads one of the six records to learn whether its owner decision is still open, which check
holds it, or what its limit is. Today the records call decided owner decisions open (OD-1, OD-2, OD-5), name retired
scripts as their checks, name a test that does not exist, and leave an open method question unstated. After this
feature each record states the current status, names a check that exists (or says plainly that none does), and says
why it was corrected.

**Why this priority**: the register is the evidence trail behind the packaging, usability and render decisions; a
wrong category misleads the release review.

**Independent Test**: read the six records in the register and in its Markdown view; every corrected field matches
the current packaging document, the registered checks and the render decision, and carries a reason.

**Acceptance Scenarios**:

1. **Given** record S170, **When** a reader reads its decision, **Then** it says OD-2 was decided by the owner on
   2026-11-30 ("verify, then ship", S200) and gives the reason for the correction.
2. **Given** record S171, **When** a reader reads its decision, **Then** it names the registered check
   governance.distribution instead of the retired script and says OD-1 is decided (written offer, requests through
   a GitHub issue), with the reason.
3. **Given** record S172, **When** a reader reads its decision, **Then** it says OD-5 was decided on 2026-11-30
   (S201), with the reason.
4. **Given** record S431, **When** a reader reads its limitations, **Then** they state that the sensitivity of the
   prediction to where the mental operator is placed was not studied and is an open method question of the MG-314
   baseline, with the reason.
5. **Given** record S453, **When** a reader reads its test field, **Then** it names no test that does not exist: it
   says QRhiWidget is research-only in the MG-407 render decision (recorded there as S429) and that no automated
   test holds that status, with the reason.
6. **Given** record S971, **When** a reader reads its test field, **Then** it names the registered check
   governance.release_docs instead of the retired script, with the reason.

---

### User Story 2 - Nothing else in the register moves (Priority: P1)

A reviewer compares the register before and after the change.

**Why this priority**: AC-2; the register is shared by research and engineering and holds historical hashes.

**Independent Test**: compare every record other than the six, field by field, with the parent revision; all equal.

**Acceptance Scenarios**:

1. **Given** the register at the parent revision, **When** it is compared with the changed register, **Then** only
   the named fields of the six records differ, in both the record file and the Markdown view.
2. **Given** the changed register, **When** the register checks run, **Then** they pass with the same counts as
   before (652 sources, 165/165 features covered, 0 errors).

### Edge Cases

- A corrected field must not invent a new decision: it only reports decisions already recorded in the packaging
  document (section 4) and the render decision.
- The category of each record (legal-license, hci, api-spec) is right and stays unchanged; only the stated status,
  check or limit changes.
- S429 and S453 both describe the same Qt class; merging them is out of scope (it would change other records).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: S170's decision MUST state OD-2 as decided ("verify, then ship", 2026-11-30, S200) and end with a
  correction note giving MG-3535 and the reason.
- **FR-002**: S171's decision MUST name governance.distribution instead of distribution_check.py and state OD-1 as
  decided (written offer, requests through a GitHub issue; packaging.md section 4 gives no date for OD-1, so none is
  stated), with a correction note.
- **FR-003**: S172's decision MUST state OD-5 as decided (2026-11-30, S201), with a correction note.
- **FR-004**: S431's limitations MUST state the operator-placement sensitivity as an unstudied limit of the MG-314
  baseline, with a correction note.
- **FR-005**: S453's test field MUST say that the research-only status is recorded in the MG-407 render decision
  (as S429) and that no automated test holds it, with a correction note.
- **FR-006**: S971's test field MUST name governance.release_docs instead of scripts/release_docs_check.py, with a
  correction note.
- **FR-007**: The Markdown view MUST show the same corrected text for each of the six records.
- **FR-008**: No other record, field, feature-map line or header MUST change (AC-2).
- **FR-009**: The register checks `mg_repo_check research-register` and `mg_repo_check source-register` (with its --self-test), whose CTest registrations governance.research_register and governance.source_register_duplicates were retired by phase 2 D3 (cf1b87619), plus the registered research.review_gate and research.review_gate_negative MUST pass after the change (0 errors; warnings unchanged at 10).

### Key Entities

- **Source record**: one line of the register with id, category, decision, limitations, test and other fields.
- **Correction note**: a closing sentence "Corrected by MG-3535 (2026-12-18): <reason>." in the corrected field.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 records carry the corrected field and a correction note, in both the record file and the view.
- **SC-002**: 0 records other than the six differ from the parent revision.
- **SC-003**: Both register checks pass with 0 errors and unchanged source and feature counts.

## Assumptions

- The reason is written into the corrected field itself, because the record format has no separate correction field
  and adding one would change the reader.
- The owner decisions cited are those recorded in docs/lab/engineering/release/packaging.md section 4; no decision
  is made here.
- Data-only change: no product code, build file or test changes; the existing register checks are the tests.
