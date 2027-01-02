# Feature Specification: Unlocatable critique rounds carry no bar (MG-2672)

**Feature Branch**: `feat/spec-ahead-5` (spec directory `2672-mg-2672-extends-mg-701-frozen-critique-statement-generator-for-check`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2672 (R8-399; unit CX015-0148), a rule-8 addition to the passed MG-701 frozen critique statement generator,
started under owner decisions 311 and 323 (scheduling group R7-G061, evaluation). AC-1: leave an unlocatable critique
without a bar highlight in the critique round record (test addition). AC-2: byte identity and manifest checks exist; the
historical pre-run order is independently unverified (recorded as covered by eng-e1-remainder-receipts:184).

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: What decides that a round is "not located": only a missing target finding, or also song-level findings? → A: A
  missing target finding, or a finding whose first bar or bar count is below 1. MG-216 findings are always bar, track
  or phrase slices, so there is no song-level kind to add.
- Q: Should an unlocated round still be kept or rolled back as before? → A: Yes; the keep/rollback decision, its reason
  and every other record field are unchanged. Only the citation's place changes.
- Q: What text does the agent finding show? → A: The existing explanation followed by " (not located in the song)",
  and its place text (NavigationTarget text) reads "not located in the song".
- Q: Which readers show a critique round's place? → A: Only the agent findings view (FindingsView text and the
  studio panel built on it); the workspace CLI and MCP tools print the workflow's stop reason, not round citations, so
  they need no change.
- Q: Is AC-2 a task? → A: No build work: the ledger marks it covered; the spec records the unverifiable historical
  pre-run order as a limitation, and the analysis reports it.

## Background

MG-701 froze a statement set whose "wrong bar" class only works if a critique's place in the song is either real or
absent. The durable critique loop records each round with a citation of the finding it targeted. When the targeted
finding cannot be found in the measured critique (or names no bar), the citation keeps its default first bar 1 and bar
count 1, so every reader (the agent findings view and the studio highlight built on it) points at bar 1 as if the
critique were located there. A statement checker scored against such records would then judge a "bar 1" claim that no
measurement made.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An unlocatable critique round shows no bar (Priority: P1)

A musician reviews the critique rounds of a song. A round whose target finding has no place in the song is listed as
"not located": no bar number is shown and nothing in the song is highlighted. Rounds with a real place are unchanged.

**Why this priority**: AC-1; a wrong bar highlight misleads the person and corrupts the checker's "wrong bar" class.

**Independent Test**: a planted critique round whose target finding id is absent from the measured critique is stored;
the stored record says it is not located and carries no bar; the agent findings built from it have no navigation
target; a located round in the same loop keeps its bar and target.

**Acceptance Scenarios**:

1. **Given** a round whose target finding is not in the measured critique, **When** the round is stored, **Then** its
   record has `located: false` and no `bar` or `bars`.
2. **Given** that record, **When** agent findings are built, **Then** the critique-round finding has no bar and no
   navigation target, and its explanation ends with "(not located in the song)".
3. **Given** a round whose target finding has a bar, **Then** the record and its finding are byte-identical to the
   behaviour before this feature.
4. **Given** a stored round record written before this feature (no `located` field), **When** it is read, **Then** it is
   treated as located with its stored bar (old route), and re-serialising it gives the same bytes.

### Edge Cases

- A finding with a bar count below 1 or a first bar below 1 is treated as not located (it cannot be highlighted).
- The citation check (`orch.critique.citation`) refuses to verify an unlocated citation against a slice: it reports
  "not located" instead of matching bar 1.
- The findings view text says "not located in the song" for such rounds.
- The studio's highlight reads the agent finding's navigation target; with none, nothing is highlighted (GUI
  confirmation is a split for the studio window slot).
- Records and replays of stored loops are unchanged; a resumed loop writes the same bytes as an uninterrupted one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A critique round citation MUST carry whether it is located; it is not located when its target finding is
  missing from the measured critique or has no valid bar range.
- **FR-002**: An unlocated citation MUST be stored with `located: false` and without `bar` and `bars`; a located
  citation MUST be stored exactly as before (no `located` field written).
- **FR-003**: Reading a stored citation without `located` MUST treat it as located (old route); a citation with `located: false`
  MUST ignore any `bar` or `bars` it carries and re-serialise without them.
- **FR-004**: An agent finding made from an unlocated round MUST have no bar and no navigation target, and say it is not
  located in the song.
- **FR-005**: The citation check MUST report an unlocated citation as not located rather than compare it with bar 1. The reviewer dashboard
  MUST ask `verifyFindingCitation` about a kept round without a place, show its words as the reason, name no bar, and not count the round
  as resolved. `verifyToolCitation` is test-only today. Comparing every stored citation with the measurement belongs to MG-2792.
- **FR-006**: AC-2 needs no product change: byte identity and manifest checks of the MG-701 set already exist (covered,
  eng-e1-remainder-receipts:184). The historical pre-run order of the frozen set cannot be re-verified after the fact and
  is out of scope; the spec records it as an accepted limitation.
- **FR-007**: No metric value, stored score or registry row changes; nothing the CHART reads changes; tests use no
  provider and no spend.

### Key Entities

- **Critique citation**: tool, metric, kind, track, located, bar and bars (only when located), value, typical, deviation.

## Success Criteria *(mandatory)*

- **SC-001**: The planted unlocated round yields a record without a bar and a finding without a target; with MG-701
  behaviour restored (default bar 1 kept) the test fails.
- **SC-002**: Every existing durable-critique and agent-findings test passes unchanged.
- **SC-003**: Old stored records round-trip byte-identically.

## Assumptions

- The critique round record and agent findings are not read by the CHART; no research ruling is needed.
- GUI highlight confirmation in src/gui is proposed as a split for the studio window slot.
- Size: about 1.5 h; no split needed beyond the GUI part.
