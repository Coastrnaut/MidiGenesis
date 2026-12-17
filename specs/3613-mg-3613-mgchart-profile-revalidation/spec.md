# Feature Specification: MG-3613 · F06 Profile revalidation

**Feature Branch**: `speckit/f-catalogue-a` (spec written after the work, describing it as built)

**Created**: 2026-12-17

**Status**: Draft (retrospective)

**Input**: User description: "MG-3613 (F06 Profile revalidation), as built and accepted in the ledger." Programme row F06
(owner decision 115). Ledger scope: revalidate the performance profiles per registration, building on the MG-3605
profiles. Ledger acceptance: each profile is re-measured or marked not run with the reason; differences from MG-3605
profiles are listed. Built on feat/f04-f09-catalogue (79c326497, table at 3dfe8f526), gated in batch gate
20261217T051341Z (source 4e3baefae).

## Clarifications

### Session 2026-12-17

Resolved autonomously (no owner available; documented defaults).

- Q: Which 175 profiles are meant, the registered ones or the historical ones? → A: The census rows of class
  "profile" (MG-3611): 175 historical IDs, all still registered, so both sets are the same.
- Q: What does "differences from MG-3605 profiles are listed" require when MG-3605 left only counts? → A: A
  count-level comparison (175 profiles, 47 attack-motion: both reproduce, so the list of differences is empty), plus an
  explicit statement that a per-profile comparison was not possible because no per-profile MG-3605 table exists.
- Q: Where are the no-change profiles listed for F07? → A: In the gaps column of tests/catalog/overlap.tsv (MG-3614),
  "profile changes nothing on the four synthetic lanes" (13 rows).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every profile is re-measured on fixed lanes (Priority: P1)

A maintainer of the MGChart programme needs each of the 175 performance profiles (direct edits of existing notes)
run on the same fixed synthetic lanes, with the outcome per lane: which fields changed on how many original events,
a no-op with its kind, or a refusal with its code.

**Why this priority**: F07 classifies profiles from these outcomes and the study contract needs to know which
profiles really edit which fields.

**Independent Test**: the revalidation table has 175 profiles x 4 lanes = 700 rows, each with an outcome.

**Acceptance Scenarios**:

1. **Given** the 175 profiles and four synthetic lanes (lead, bass, chords, drums; D minor fixture context), **When**
   the revalidation runs, **Then** each of the 700 runs records outcome, changed events, changed fields and events
   changed per field.
2. **Given** the 47 attack-motion profiles (those that may move a note start), **When** a reader filters the table,
   **Then** they are flagged and all lie inside the 175.
3. **Given** a no-op, **When** a reader checks it, **Then** its kind is one of: no matching event or pulse, or role or
   instrument mismatch (percussion editor on a pitched lane, pitched articulation on a percussion lane).

---

### User Story 2 - Contract checks on every run (Priority: P1)

Every run is checked against the profile contract: only declared fields change, no attack is added, removed or
duplicated, and the same input gives the same output.

**Independent Test**: the regression test reports 0 contract violations and 0 nondeterministic runs.

**Acceptance Scenarios**:

1. **Given** a run, **When** an undeclared field changes or an attack appears or disappears, **Then** it is a violation.
2. **Given** a run repeated with the same input, **When** the outputs differ, **Then** it is counted nondeterministic.

---

### User Story 3 - What was not run, and the MG-3605 comparison, are stated (Priority: P2)

Properties the revalidation could not exercise are recorded as not run with the reason, and the comparison with the
earlier MG-3605 profile report is stated, including what it could not compare.

**Independent Test**: the summary names each not-exercised property with its reason and states the MG-3605 comparison.

### Edge Cases

- A profile that changes nothing on any of the four lanes: listed (13) as needing a matching supplied fixture.
- A profile that refuses on a lane: recorded with its refusal code (motif.invalid on polyphonic lanes, edit.wrap,
  edit.scope).
- Field locks are applied by the chart layer, not by the editor, so the editor-level run cannot show them.
- A rounded-away change (an edit that rounds back to the original value) was never reported by any editor.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The revalidation MUST run every one of the 175 profiles on four fixed synthetic lanes and record one row
  per run (700 rows).
- **FR-002**: Each row MUST carry: profile, adapter, declared fields, attack-motion flag, lane, outcome, changed
  events, changed fields, events changed per field, violations and an output fingerprint.
- **FR-003**: Outcomes MUST be one of: changed, no-op with kind, refused with code.
- **FR-004**: Each run MUST be checked for undeclared field changes and added, removed or duplicated attacks, and for
  determinism on repeat: the same profile on the same lane runs twice and the two output fingerprints must be equal.
- **FR-005**: The run MUST be repeatable as an automated check that fails on any violation or nondeterministic run.
- **FR-006**: Properties not exercised (field locks, rounded-away changes) MUST be marked not run with the reason.
- **FR-007**: The comparison with the MG-3605 profile report MUST be stated: which counts reproduce and what could not
  be compared.
- **FR-008**: Profiles that change nothing on any lane MUST be listed as gaps for F07 (the overlap table's gaps column).

### Key Entities

- **Profile run row**: the FR-002 fields for one profile on one lane.
- **Summary**: counts per outcome and kind, not-run properties, MG-3605 comparison, no-change list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 175 of 175 profiles and 47 of 47 attack-motion profiles are accounted for, in 700 runs.
- **SC-002**: Outcomes sum to 700: changed 530, no-op 152 (88 no matching event or pulse, 64 role or instrument
  mismatch), refused 18.
- **SC-003**: 0 contract violations and 0 nondeterministic runs.
- **SC-004**: 2 of 2 not-exercised properties are named with a reason; 13 no-change profiles are listed.
- **SC-005**: Re-running the revalidation on the gated build reproduces the private table byte for byte.

## Assumptions

- The MG-3605 handoff reported 175 profiles and 47 attack-motion profiles as counts only; no per-profile MG-3605 table
  exists, so the listed difference is at count level (none) and per-profile differences cannot be listed.
- The table is a working file outside the repository, cited by path and SHA-256; the shipped part is the check and
  its CTest.
- Depends on MG-3611 (census). Consumers: MG-3614 (F07 overlap and gaps), MG-3616 (F09 matrix).
- The takeover's F06 text also asks to distinguish an unsupported operation; refusals carry their codes, which cover it.
