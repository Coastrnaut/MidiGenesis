# Feature Specification: Stale proposal accepted only when scope and read set are disjoint

**Feature Branch**: `feat/mg-1226-1239-workspace`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1239. A stale proposal is accepted only when its scope and read set are disjoint from
the intervening changes and the MG-745 semantic check passes on the new head; otherwise refused naming the conflicting
bars and tracks. An option beside the whole-head refusal. AC-1: bass bars 9-16 on rev 3, rev 4 changed only drums
bars 1-8: accepted with a semantic_check field. AC-2: rev 4 changed chords under bars 9-16: refused with the chord bars
named. AC-3: disjoint scope but MG-745 finds a register collision on the new head: refused with that finding."

## Clarifications

### Session 2026-12-12

Resolved by the agent with reversible defaults (no owner question, per the standing autonomy rule):

- Q: Which tracks are in the read set when the caller names none? → A: Only the proposal's scope tracks plus the shared context (chords, key, meter and tempo, form), as in MG-1238; other tracks are covered by the semantic check, not the read set.
- Q: Which semantic findings refuse? → A: Every finding the placement adds (kinds register_collision, parallel_fifths, parallel_octaves, chord_fit_drop); none is downgraded to a warning (the conservative choice).
- Q: Who is the author of the placed version? → A: The accepting caller, exactly as for plain acceptance; the reason names the base and head revisions.
- Q: Where is the option exposed? → A: As a core acceptance mode in this feature; the studio CLI flag is a follow-up (recorded in Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Keep a proposal when only unrelated music moved (Priority: P1)

A bass proposal for bars 9-16 was made on version 3. The person then edited the drums in bars 1-8 (version 4). Today
the proposal is refused because the head moved, and the work is lost. With the disjoint acceptance option, the
proposal's bass for bars 9-16 is placed onto version 4, checked, and committed as version 5, and the result reports
the semantic check it passed.

**Why this priority**: the whole-head refusal is the planted failure.

**Independent Test**: bass proposal on version 3, drums bars 1-8 edited in version 4, accept with the option.

**Acceptance Scenarios**:

1. **Given** the bass proposal on version 3 and a drums-only edit of bars 1-8 in version 4, **When** it is accepted
   with the disjoint option, **Then** a new version is committed whose bass in bars 9-16 is the proposal's, whose drums
   are version 4's, and the result carries a `semantic_check` field (status `passed`, findings 0, base and head
   revisions).
2. **Given** the same case, **When** it is accepted without the option, **Then** it is refused as before (whole-head
   refusal unchanged).

---

### User Story 2 - Refuse when the read context changed (Priority: P1)

**Why this priority**: a scope-only check would put the bass on chords it never saw.

**Acceptance Scenarios**:

1. **Given** the bass proposal on version 3, **When** version 4 rewrote the chords under bars 9-12 and the proposal is
   accepted with the option, **Then** it is refused with `ws.proposal.context_stale` naming "chords bars 9-12"; nothing
   is stored.
2. **Given** version 4 changed the bass itself inside bars 9-16, **Then** it is refused naming the scope track and
   bars.

---

### User Story 3 - Refuse when the placed proposal breaks the new head (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the bass proposal raises the bass by an octave in bars 9-16 and version 4 lowered a lead line in bars 9-16
   (a track the proposal did not read) so the placed bass now crosses above it, **When** accepted with the option,
   **Then** it is refused with `ws.proposal.semantic` naming the finding (kind `register_collision`, bar, tracks);
   nothing is stored.

### Edge Cases

- Head unmoved: the option behaves as plain acceptance (no placement; `semantic_check` status `not_needed`).
- A scope track missing from the head is a scope change (refused by the context check).
- Locked notes on the head inside the scope keep the service's lock refusal.
- A finding already present on the head is not counted (only findings the placement adds).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An acceptance option "accept if disjoint" MUST exist beside the default whole-head refusal; the default is
  unchanged.
- **FR-002**: With the option and a moved head, the proposal's context (MG-1238) MUST be checked first; any finding
  refuses with `ws.proposal.context_stale` naming kinds, bars and tracks.
- **FR-003**: Otherwise the proposal's scope region (its tracks, notes starting in [scope begin, scope end)) MUST be
  placed onto the head: the head's notes of those tracks in that range are replaced by the proposal's; everything
  else is the head's.
- **FR-004**: The MG-745 semantic check MUST run on the placed version against the head; any finding the placement
  adds refuses with `ws.proposal.semantic` naming each finding's kind, bar and tracks; nothing stored.
- **FR-005**: Otherwise the placed version MUST be committed against the head (the service's single commit path, the
  declared scope and lock checks apply), and the result MUST carry `semantic_check`: status (`passed` or
  `not_needed`), findings count, rule set name, base revision and head revision.
- **FR-007**: The commit MUST be prepared against the head token that was checked; if the head moves again before the
  commit, the service refuses with `ws.service.stale` and nothing is stored (no retry, no second placement).
- **FR-006**: Note ids of placed notes keep the proposal's ids unless the head already uses them, then new ids are
  allocated.

### Key Entities

- **Disjoint acceptance result**: the commit result plus `semantic_check`.

## Success Criteria *(mandatory)*

- **SC-001**: The drums-only head move leads to one new version with the proposal's bass (a whole-head refusal fails
  the check).
- **SC-002**: The chord rewrite is refused naming bars 9-12 (a scope-only check fails).
- **SC-003**: The crossing lead is refused with a `register_collision` finding; a placement that ignores the semantic
  check fails.

## Assumptions

- The option is a core API option in this feature; surfacing it in the studio CLI is a follow-up.
- The semantic check is the MG-745 merge check (voice crossing, parallel fifths and octaves, chord-fit drop).
