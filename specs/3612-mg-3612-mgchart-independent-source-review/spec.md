# Feature Specification: MG-3612 · F05 Independent source review

**Feature Branch**: `speckit/f-catalogue-a` (spec written after the work, describing it as built)

**Created**: 2026-12-17

**Status**: Draft (retrospective)

**Input**: User description: "MG-3612 (F05 Independent source review), as built and accepted in the ledger." Programme
row F05 (owner decision 115). Ledger scope: per-ID independent review of native implementation, operation, schema,
mathematical claim and fixtures with a primary disposition and capability flags. Ledger acceptance: every census ID has
a disposition and flags from a reviewer independent of the author; source-only conclusions are marked. Built on
feat/f04-f09-catalogue (review at audit SHA 99b4c9240; fixes 6dd9bbc20 and 512ba8ba5), gated in batch gate
20261217T051341Z (source 4e3baefae).

## Clarifications

### Session 2026-12-17

Resolved autonomously (no owner available; documented defaults).

- Q: Which fields are the "capability flags" the ledger asks for? → A: The five per-row capability fields: state,
  seed policy (declared and observed), complexity, thread assumptions and existing-part adapter. F07 later derives its
  independent flags (generator, direct-edit profile, attack motion, filter, direct edit) from these and the census.
- Q: Which rows count as "disputed" for the second reviewer? → A: Every row whose first disposition is defect or
  claim-overstated (14 + 10 = 24).
- Q: The review summary says no generator code was changed, but fixes landed later under the same ID; which state does
  this feature describe? → A: Both, in order. The review (source-only, audit SHA 99b4c9240) records the dispositions
  as found; the fixes (6dd9bbc20) and text corrections (512ba8ba5) came after, under the owner's 2026-12-16
  instruction to implement all 30 items, and emptied the declared-exception list. Dispositions stay as recorded.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reviewed row for every census ID (Priority: P1)

Before any catalogue strategy is consolidated, kept or fixed, the programme needs each of the 292 census IDs read in
source by someone who did not write it: where it is implemented, what it claims, whether the code does what it claims,
its parameters and units, dependencies, state, seed policy, cost and thread assumptions, which existing-part surface
reaches it, which tests exercise it, which claims no test exercises, and one primary disposition.

**Why this priority**: F07 (overlap) and F09 (verification matrix) classify and test IDs from these rows.

**Independent Test**: the two first-review tables together have exactly one row per census ID (292), each with a
source location and one of the four dispositions.

**Acceptance Scenarios**:

1. **Given** the census of 292 IDs, **When** the review tables are joined, **Then** every ID has one row with evidence
   (file and line, implementation symbol) and a disposition: confirmed, confirmed-with-notes, defect or claim-overstated.
2. **Given** a row, **When** a reader checks it, **Then** it states the capability flags: state (stateless, rng-only,
   stateful), declared and observed seed policy, complexity, thread assumptions and existing-part adapter.
3. **Given** the review method, **When** a reader checks a conclusion, **Then** the review states that it is source-only
   (no execution) and rows that depend on an assumption say so.

---

### User Story 2 - An independent second reviewer checks disputes and families (Priority: P1)

Every disputed row (defect or claim-overstated) and at least one example per family are checked by a second reviewer
independent of both first reviewers and of the code's authors.

**Why this priority**: the ledger acceptance requires independence; a single reader's defect claim could be wrong.

**Independent Test**: the second-review table lists every disputed row and one or more samples per family, each with a
verdict (agree, partly, disagree, new finding) and a reason.

**Acceptance Scenarios**:

1. **Given** the 24 disputed rows, **When** the second reviewer reads them, **Then** each has a verdict and a reason.
2. **Given** the family samples, **When** the second reviewer finds something new, **Then** it is recorded as a new
   finding and fed back as a defect.

---

### User Story 3 - Defects and overstated claims are acted on (Priority: P2)

Each confirmed defect gets either a fix with a regression case, or a declared exception with its reproducer; each
overstated claim gets its text corrected.

**Independent Test**: the defect regression test passes, and no declared exception remains for a fixed defect.

**Acceptance Scenarios**:

1. **Given** the 14 defects, **When** the fixes land, **Then** each reproducer refuses with a named cause or runs cleanly,
   and the committed catalogue fixtures stay byte-identical.
2. **Given** the 10 overstated claims, **When** the texts are corrected, **Then** only descriptions or seed-policy reasons
   change, not outputs.

---

### User Story 4 - The review time is measured before scaling (Priority: P3)

A stratified sample (mature, stateful, overlapping and adapter-reached entries) is timed first and the estimate for
the rest re-made from the measurement.

**Independent Test**: each slice has a timing note with the sample, the measured minutes per ID and the re-estimate.

### Edge Cases

- A defect reachable only from a narrow register or a rare meter: recorded with the exact reproducer and whether the
  registry can reach it.
- Undefined behaviour that no test may execute: declared source-only with its reproducer until fixed.
- An untested claim: listed in the row; it is a gap, not a defect.
- A family sample where the second reviewer only partly agrees: recorded as "partly" with the reason.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The review MUST cover every census ID (292) exactly once across the first-review slices.
- **FR-002**: Each row MUST carry: source location, claim, claim trace, parameters and units, dependencies, state, seed
  policy (declared vs observed), complexity, thread assumptions, existing-part adapter, tests, untested claims, one
  primary disposition (confirmed, confirmed-with-notes, defect, claim-overstated) and notes.
- **FR-003**: The review MUST state that its conclusions are source-only, and rows depending on an unverified
  assumption MUST say so in their notes.
- **FR-004**: A second reviewer independent of the first reviewers and the code's authors MUST check every defect and
  claim-overstated row and at least one sample per family, giving a verdict and reason per row.
  A family is the second reviewer's grouping: an ID prefix shared by several registrations (for example at_, rg_,
  motif_), and one pooled family, catalog-misc, for the prefixes with one or two IDs registered in catalog.cpp
  (64 IDs at the audit SHA).
- **FR-005**: Each defect MUST end with a fix plus a regression case, or a declared exception with its reproducer.
- **FR-006**: Each overstated claim MUST end with corrected catalogue text, without changing generator output.
- **FR-007**: The committed catalogue fixtures MUST stay byte-identical after the defect fixes.
- **FR-008**: A stratified sample MUST be timed first and the estimate for the remaining IDs re-made from it.
- **FR-009**: Untested claims MUST be surfaced per ID.

### Key Entities

- **Review row**: the FR-002 fields for one ID.
- **Second-review row**: id, family, first disposition, second verdict, failure kind, reachability, checked source, reason.
- **Defect regression**: a reproducer per fixed defect with its expected refusal or clean run.
- **Timing note**: sample IDs, measured minutes per ID, re-estimate, final measurement.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 292 of 292 census IDs have a review row and a disposition (167 confirmed, 101 confirmed-with-notes,
  14 defect, 10 claim-overstated at the audit SHA).
- **SC-002**: 24 of 24 disputed rows have a second verdict; each of the 44 families (FR-004) has at least one
  second-reviewer row (36 family samples plus the disputed rows; the pooled catalog-misc family has one sample).
- **SC-003**: 14 of 14 defects are fixed with regression cases, and the regression check reports 0 failures; the
  declared-exception list is empty.
- **SC-004**: 10 of 10 overstated texts are corrected, with 0 changes to catalogue fixtures.
- **SC-005**: Every ID with an untested claim is listed (103 rows name one).

## Assumptions

- "Independent of the author" means the reviewers are agents that did not write the reviewed generator code; the
  second reviewer did not write either first slice.
- The large review tables are working tables kept outside the repository and cited by path and SHA-256; what ships
  is the fixes, the regression cases and the overlap table that consumes the dispositions (MG-3614).
- Depends on MG-3611 (the census). Consumers: MG-3614 (F07), MG-3615 (F08 unit table), MG-3616 (F09 matrix).
- The takeover's F05 text also asks to link findings to source symbols at the audit SHA; the rows carry file, line and
  symbol at 99b4c9240.
