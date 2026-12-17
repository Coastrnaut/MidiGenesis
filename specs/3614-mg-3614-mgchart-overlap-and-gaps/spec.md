# Feature Specification: MG-3614 · F07 Overlap and gaps

**Feature Branch**: `speckit/f-catalogue-a` (spec written after the work, describing it as built)

**Created**: 2026-12-17

**Status**: Draft (retrospective; the gated tasks.md T001-T003 and its findings are kept unchanged)

**Input**: User description: "MG-3614 (F07 Overlap and gaps), as built and accepted in the ledger." Programme row F07
(owner decision 115). Ledger scope: find overlapping, duplicate and missing catalogue capabilities from the review and
profiles. Ledger acceptance: a matrix names every overlap and gap with evidence and a proposed disposition. Built on
feat/f04-f09-catalogue (table at 3dfe8f526, committed in 40cb389c5), gated in batch gate 20261217T051341Z (source
4e3baefae).

## Clarifications

### Session 2026-12-17

Resolved autonomously (no owner available; documented defaults).

- Q: What counts as "every gap" for the matrix? → A: The two gap kinds the inputs can show: a profile that changes
  nothing on the four synthetic lanes (F06), and a claim the F05 reviewer recorded as untested and that no later test
  covers. Missing capabilities outside the census are out of scope (the census defines the catalogue).
- Q: Must the gated tasks.md be rewritten to the new spec? → A: No. T001-T003 and the findings section stay as gated;
  new work is appended after them.
- Q: Which "proposed disposition" values are allowed? → A: "keep" or "consolidate: no (no differential proof)"; a
  consolidation needs source and differential proof, of which there is none.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One classified row per catalogue ID (Priority: P1)

A maintainer deciding whether any catalogue entries can be merged needs every one of the 292 IDs in one table with a
primary category, independent capability flags, the peers it shares code with, close-output pairs, peers with the same
profile effect, its gaps and a recommendation.

**Why this priority**: consolidation without this evidence risks deleting a distinct function.

**Independent Test**: the table has 292 rows, one per census ID, each with a primary category and a recommendation.

**Acceptance Scenarios**:

1. **Given** the census, the F05 review, the F06 runs and the generator pair report, **When** they are joined, **Then**
   each ID has one primary category: distinct function, shared code with distinct parameters, defect fixed (F05),
   distinct with a corrected claim (F05), or suspected equivalent (needs differential proof).
2. **Given** a row, **When** a reader checks its flags, **Then** generator, direct-edit profile, attack motion, filter
   (policy selector) and direct edit (policy action) are separate flags, and every attack-motion ID is also a profile.

---

### User Story 2 - No consolidation without differential proof (Priority: P1)

A recommendation to consolidate needs source evidence and differential evidence; a shared score, name or sample
output is not proof.

**Independent Test**: no row recommends consolidation; rows with close or identical-effect peers say why not.

**Acceptance Scenarios**:

1. **Given** two IDs with close outputs (pair distance below 0.75), **When** no proof of equivalence exists, **Then** the
   recommendation is "consolidate: no (no differential proof)" and both legacy names stay.

---

### User Story 3 - Every gap is named (Priority: P1)

Each ID whose behaviour is unverified gets a named gap: a profile that changes nothing on the four synthetic lanes, or
a claim that no test exercises (from the F05 review).

**Independent Test**: the gap column lists every no-change profile from F06 and every ID whose F05 row names an
untested claim that is still untested.

### Edge Cases

- An untested claim later covered by a regression case (tintinnabuli's triad claim, F05 defect regression): no longer a
  gap; the covering test is named in tasks.md.
- An F05 untested-claim text that itself contains the word "untested": still a gap.
- Profiles with identical effect on all four lanes: none exist; the column stays for future runs.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The matrix MUST hold exactly one row per census ID (292).
- **FR-002**: Each row MUST carry one primary category (the five listed in US1 scenario 1), the independent flags, shared-code
  peers, close-output pairs (distance below 0.75), same-profile-effect peers, gaps and a recommendation.
- **FR-003**: Consolidation MUST NOT be recommended without source and differential proof; legacy names MUST be kept;
  each row's recommendation is "keep" or "consolidate: no (no differential proof)".
- **FR-004**: Filters (11 selectors) MUST be kept separate from direct edits (175 profiles, 3 actions) and from other
  entries (103).
- **FR-005**: The 47 attack-motion IDs MUST all lie inside the 175 profiles.
- **FR-006**: The gap column MUST name every no-change profile (F06) and every ID whose F05 untested_claims value names
  a claim (anything other than empty, "none" or "-") that no committed test under tests/ exercises; such a claim is
  "still untested".
- **FR-007**: Open findings (no-change profiles, untested claims) MUST be listed for later items with their counts.
- **FR-008**: The matrix MUST ship in the repository beside the verification matrix.

### Key Entities

- **Overlap row**: id, class, primary_category, flags, shared_code_with, close_output_pairs(<0.75),
  same_profile_effect_on_4_lanes, gaps, recommendation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 292 of 292 IDs classified: 220 distinct function, 48 shared code, 14 defect fixed, 10 claim corrected,
  0 equivalent.
- **SC-002**: 0 consolidation recommendations; 26 rows explain "no differential proof".
- **SC-003**: 47 of 47 attack-motion IDs are profiles; flags count 11 filters and 3 direct-edit actions.
- **SC-004**: 13 of 13 no-change profiles and 102 of 102 still-untested F05 claims (103 F05 rows name a claim; the
  tintinnabuli triad claim is now covered by catalog.f05_defect_regressions) are named as gaps.

## Assumptions

- Inputs: F04 census (MG-3611), F05 review (MG-3612), F06 profile table (MG-3613) and the MG-253 generator pair report;
  the private join script and inputs are cited by path and SHA-256.
- Consumers: later F-items that supply fixtures for no-change profiles and tests for untested claims.
- "Diagnostics" in the takeover's F07 text are entries outside the selector, action and profile classes; they fall in
  class "other" here.
