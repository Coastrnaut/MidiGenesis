# Feature Specification: Sorts with real ties get a stated order

**Feature Branch**: `feat/g-runs-export`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3466. Seven ties can decide a result: reversed album motifs, originality rows, suite label notes, the top voice of the lab, semantic descriptors, sections and chords of the round-trip projection. MG-2769 research note R8 marks them open. AC-1 each of the seven has a last sort field that makes the order complete, or is a stable sort with a note that says why the input order is right. AC-2 a planted input with more than 32 equal elements gives the same result on Windows, Linux and macOS for each of the seven. AC-3 outputs that change are listed with old hash, new hash and reason; registered results are not made again. AC-4 no note says 'follow-up id not allocated yet'."

**Ledger scope**: Predecessor MG-2769 (pending; its reviewed list of order sites, tests/core_standalone/order_sites.tsv, is on this branch and this feature only changes seven of its rows: divergence note). Started under owner decision 323.

## Clarifications

### Session 2026-12-21

- Q: Which sites keep the input order and which get a completed key? → A: A stable sort where the input order is the written order and is the right one (reversed motif, lab top voice, semantic descriptor: FR-001, FR-004, FR-005); a completed key where two lists are compared or the list is reported and the input order is an accident of how it was gathered (originality rows, suite notes, round-trip sections and chords: FR-002, FR-003, FR-006). Stable sorts keep today's bytes for every input the supported compilers already sort stably (short lists), so they move the fewest outputs (reversible lead decision, autonomous run).
- Q: How is "the same result on Windows, Linux and macOS" shown? → A: One test asserts the stated order on a planted input with 40 tied items; the same test runs in the Windows, Linux and macOS CI jobs, so a pass on all three is the cross-platform proof (FR-008, SC-002).
- Q: What counts as a changed output to report? → A: Any existing test golden or pinned hash that changes after the edit; the report names each with old and new hash and the tie. Experiment outputs and frozen records are never regenerated (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The same input gives the same result on every platform (Priority: P1)

A person runs an album motif map, an originality screen, a transform suite check, a lab top voice, a semantic descriptor or an MGL round-trip comparison on Windows, Linux or macOS. Where two items compare equal in the sort that orders them, the result no longer depends on how each platform's sort happens to arrange equal items: each of the seven sorts states its order.

**Why this priority**: AC-1 and AC-2; a result that changes with the platform breaks reproduction.

**Independent Test**: For each of the seven, a planted input with more than 32 items that tie in the old order key runs through the product function; the result equals the order the rule states (computed independently in the test).

**Acceptance Scenarios**:

1. **Given** a motif whose notes end together (so they start together when reversed) and more than 32 such notes, **When** the album motif map reverses it, **Then** the reversed notes keep their original order among equal starts.
2. **Given** more than 32 originality rows with the same overlap, source, reference track and song track, **When** the screen sorts its rows, **Then** they are ordered by source position and reference line after the old keys.
3. **Given** more than 32 suite label notes with one onset and pitch, **When** the suite compares a label with an occurrence, **Then** both sides are ordered by duration and velocity after onset and pitch, so the comparison does not depend on input order.
4. **Given** more than 32 notes with one onset and pitch, **When** the lab takes the top voice, **Then** the first of them in the input is kept.
5. **Given** more than 32 notes with one onset and pitch, **When** the semantic descriptor is made, **Then** the last of them in the input gives the velocity and duration.
6. **Given** more than 32 sections that share a start bar, or chord pieces that share a start, **When** the round-trip projection is made, **Then** they are ordered by every remaining field, so two equal projections compare equal whatever their input order.

---

### User Story 2 - Changed outputs are named (Priority: P2)

A reviewer sees which outputs changed and why, and no registered result is made again.

**Why this priority**: AC-3 and the lead rule (byte-identical unless a sort really had ties).

**Independent Test**: The product's existing tests and goldens run unchanged; any golden that changes is listed in the report with old hash, new hash and the tie that caused it.

**Acceptance Scenarios**:

1. **Given** the existing tests and goldens, **When** they run after the change, **Then** they pass unchanged, or each changed golden is listed with old hash, new hash and reason.
2. **Given** the reviewed list of order sites, **When** it is read after the change, **Then** none of the seven is marked as an open tie and no note says that a follow-up id is not allocated (AC-4).

### Edge Cases

- Fewer than 17 tied items: today's sorts already keep input order on the supported compilers, so a stable sort gives the same bytes; a completed key may reorder them only when the items really tie.
- Items that are equal in every field: any order gives the same result (the list states "values").
- An eighth open tie (MG-3607, chart_identity.cpp) is owned by another id and stays as it is.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Reversed album motifs MUST keep the input order among notes with one new start (stable sort), with a note that the prime order is the right order.
- **FR-002**: Originality rows MUST be ordered by overlap, source, reference track, song track, then source position and reference line, which never tie (one row per source line and song track).
- **FR-003**: Suite label notes MUST be ordered by onset, pitch, duration and velocity, so equal note sets compare equal.
- **FR-004**: The lab top voice MUST keep the first input note of one onset and pitch (stable sort), with a note that this is the earlier written note.
- **FR-005**: The semantic descriptor MUST take the last input note of one onset and pitch (stable sort), with a note why.
- **FR-006**: Round-trip sections MUST be ordered by start bar, then bars, type, energy and tension; round-trip chord pieces by start, then duration, symbol, root, pitch classes and bass.
- **FR-007**: The reviewed list of order sites MUST give each of the seven a closed reason (total or values, or a stable sort the scan accepts) with no open-tie note and no "not allocated" text.
- **FR-008**: A test MUST plant more than 32 tied items for each of the seven and compare the product's result with the stated order.
- **FR-009**: Existing outputs MUST stay byte-identical unless a sort really had ties; each changed golden MUST be named with old hash, new hash and reason.

### Key Entities

- **Order site**: one sort in the reviewed list, with its reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 7 of 7 sites have a stated order; 0 open-tie rows for MG-3466 remain in the reviewed list.
- **SC-002**: 7 of 7 planted inputs with more than 32 ties give the stated result (the same test runs on Windows, Linux and macOS CI).
- **SC-003**: The existing product tests and goldens pass; the number of changed goldens is reported (expected 0), each with old hash, new hash and reason.

## Assumptions

- "Registered results are not made again": no experiment output or frozen record is regenerated; at most a test golden changes.
- The reviewed-order scan (core.unspecified_order) does not need a list row for a stable sort; if it does, the row's reason is "values" or "total" with the stated rule.
