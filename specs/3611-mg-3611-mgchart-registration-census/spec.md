# Feature Specification: MG-3611 · F04 Registration census

**Feature Branch**: `speckit/f-catalogue-a` (spec written after the work, describing it as built)

**Created**: 2026-12-17

**Status**: Draft (retrospective)

**Input**: User description: "MG-3611 (F04 Registration census), as built and accepted in the ledger." Programme row F04
of the MGChart takeover programme (owner decision 115, 2026-12-16). Ledger scope: reconcile every historical public
registration ID with the native registry, keeping rows for disabled, missing and aliased registrations. Ledger
acceptance: every one of the registrations has a census row with its native status; additional IDs are listed
separately. Built on feat/f04-f09-catalogue (64b5cfb92, 8a1131339), gated in batch gate 20261217T051341Z (source
4e3baefae).

## Clarifications

### Session 2026-12-17

Resolved autonomously (no owner available; documented defaults).

- Q: What counts as an "aliased" registration in the census? → A: An ID that reaches the same strategy as another ID.
  The registry has no alias mechanism: a second registration of one ID is refused, and the MG-253 alias audit rejects
  behaviourally identical IDs. So an alias can only show up as a duplicate (fails) or as a removed-plus-added pair
  (removed fails); the census lists both explicitly.
- Q: Where does the persistent per-ID census row live, given that the census report is a working table? → A: In the
  committed catalogue snapshot tests/catalog/metadata.json (one entry per registered ID with identity, version, class,
  enabled flag and surfaces, MG-3617); the census report TSV is regenerated on demand outside the repository.
- Q: Does a disabled registration count as reconciled? → A: Yes: it keeps its row, is listed as disabled, and does not
  fail the check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Reconcile the historical IDs with the live registry (Priority: P1)

Before any catalogue strategy is reviewed, consolidated or renamed, an engineer needs proof that every one of the 292
historically published strategy IDs still has exactly one native registration, and a list of anything added, removed,
duplicated or disabled since.

**Why this priority**: F05-F10 review, profile and consolidate the catalogue per ID; an unreconciled ID would be audited
twice or not at all.

**Independent Test**: run the census check against the committed historical list; it reports 292 historical and 292
registered, the added, removed, duplicate and disabled lists, and passes only when the IDs reconcile one-to-one with no
duplicate.

**Acceptance Scenarios**:

1. **Given** the historical ID list and the live registry, **When** the census check runs, **Then** it prints the
   historical and registered counts and the added, removed, duplicate and disabled lists, and passes with "292 ids
   reconciled one-to-one, 0 duplicates".
2. **Given** a historical ID with no registration, **When** the check runs, **Then** it fails and names the ID as removed.
3. **Given** an ID listed twice in the historical list or registered twice, **When** the check runs, **Then** it fails and
   names the duplicate.
4. **Given** a disabled registration, **When** the check runs, **Then** the ID keeps its row, is listed as disabled and
   does not fail the check.
5. **Given** a newly registered ID that is not historical, **When** the check runs, **Then** it is listed separately as
   added and does not fail the check.

---

### User Story 2 - One census row per ID with its native status (Priority: P1)

The reviewer needs a working table with one row per registered or historical ID: status (registered, disabled, added or
missing, where missing is a historical ID the check reports as removed), class, family, version against the fixture version, roles, seed policy, parameters and the existing-part
surfaces that reach it.

**Why this priority**: the ledger acceptance asks for a census row with native status for every registration; F05 and
F07 work from these rows.

**Independent Test**: write the census report to a folder outside the repository; it has one row per ID (292) and a
header naming every column.

**Acceptance Scenarios**:

1. **Given** the live registry, **When** the census report is written, **Then** it holds 292 rows, each with a status.
2. **Given** the committed catalogue snapshot, **When** a reader looks up any ID, **Then** it finds the same identity,
   enabled flag and class there.

---

### User Story 3 - Policy names always point at a registration (Priority: P2)

The policy selectors and policy actions name catalogue IDs. The census must refuse a policy name with no registration.

**Independent Test**: the census check lists every policy selector and action without a registration and fails if any
exists.

**Acceptance Scenarios**:

1. **Given** the 11 selectors and 3 actions, **When** the check runs, **Then** each names a registered ID.

### Edge Cases

- An alias (one strategy registered under two IDs, or a historical ID served by another ID): the registry refuses a
  second registration of the same ID, and the catalogue's alias audit (MG-253) rejects behaviourally identical IDs, so
  an alias appears as a duplicate or as a removed-plus-added pair; no silent alias row exists.
- The historical list cannot be read: the check fails with a message rather than passing on an empty list.
- A disabled strategy: kept as a census row and listed, never dropped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The census MUST compare the committed historical ID list (tests/catalog/fixtures.json, 292 IDs) with every
  native registration, disabled ones included.
- **FR-002**: The census MUST report, separately, the IDs added (registered, not historical), removed (historical, not
  registered), duplicated (in either list) and disabled.
- **FR-003**: The census check MUST fail on any removed or duplicated ID and pass with additions and disabled rows listed.
- **FR-004**: The census MUST report each registration's class (profile, action, selector, other) with the class counts.
- **FR-005**: The census MUST fail when a policy selector or action names an ID with no registration.
- **FR-006**: A census report MUST write one row per registered or historical ID with status (registered, disabled,
  added or missing), class, family (category,
  prefix), version and fixture version, enabled, roles, seed policy, parameters, profile surface fields, policy
  selector and action flags and fixture fingerprint; it is a working table written outside the repository. The
  persistent per-ID row is the committed snapshot entry in tests/catalog/metadata.json.
- **FR-007**: The census MUST read only; it changes no registration, fixture or generator output.
- **FR-008**: The census MUST be Qt-free (mg_core only) and registered in every preset that builds the core; the batch
  gate runs it in the Release suite (the gate's core step filter leaves it out, as listed by 4e3baefae).
- **FR-009**: Planted duplicate, removed, added and disabled cases MUST be detected by a self-test.

### Key Entities

- **Historical ID list**: the 292 IDs with version and fingerprint in tests/catalog/fixtures.json.
- **Registration**: a native strategy with id, version, family, roles, parameters, enabled flag.
- **Census result**: historical and registered counts; added, removed, duplicate and disabled lists; class counts.
- **Census row**: one per ID, the columns of FR-006.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 292 of 292 historical IDs reconcile one-to-one with a registration; 0 removed, 0 duplicates.
- **SC-002**: Class counts are reported and sum to the registered count (profile 175, action 3, selector 11, other 103
  at the audit revision).
- **SC-003**: Every planted census defect (duplicate historical ID, duplicate registration, removed ID, addition,
  disabled row) is detected by the self-test.
- **SC-004**: The census report has one row per ID (292) with a status.
- **SC-005**: 0 policy selector or action IDs lack a registration.

## Assumptions

- The historical public list is the committed catalogue fixture list; its 292 IDs are the takeover's "292 historical
  IDs".
- Depends on MG-3610 (F03), which keeps the 292 registration IDs separate from the 200-title table. F05 (MG-3612), F06
  (MG-3613), F07 (MG-3614) and F10 (MG-3617) consume the census.
- The takeover's F04 text also asks to join implementation and existing tests per ID; the per-ID test list is carried by
  the F09 verification matrix (MG-3616, tests/catalog/verification-matrix.json) and source symbols by the F05 review
  (MG-3612). They are outside this ledger acceptance.
