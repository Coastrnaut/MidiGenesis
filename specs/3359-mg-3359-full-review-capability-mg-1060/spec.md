# Feature Specification: Accept parts of two candidates together (MG-3359)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3359 ("wrong-target asks near MG-1060": asks the full review kept that no batch row carried; predecessor MG-1060). AC-1: a verse from one candidate and a chorus from another are accepted together [pending_amend CX012-0142]. The capability belongs to selective acceptance (MG-508), where a person takes part of one candidate; MG-1060's exact-restore rule applies to undoing it.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Are parts named by section or by bars? → A: By bars (and tracks, chords, sections flags), exactly as MG-508's selection; the person's chosen section is turned into its bars by the caller. No section-name lookup is added (FR-001).
- Q: When do two parts overlap? → A: When their bar ranges share a bar and their track sets share a track (an empty track set means every track), or when both take chords (or both take sections) in a shared bar; the preview lists an "overlap" problem naming the parts, bars and tracks, and acceptance is then refused as unsafe (cand.partial.unsafe) with nothing written (FR-002).
- Q: Must every part come from a candidate of the same target head? → A: Each part is previewed against the same target head; the combined result folds the parts over that head in the given order, and a conflict between the folded parts is a problem that blocks acceptance (FR-002, FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Take the verse of A and the chorus of B in one step (Priority: P1)

A person comparing two candidate versions likes the verse of one and the chorus of the other. They choose both parts, see one
preview of the combined result, and accept it as one new version with one decision that names both candidates and both parts.

**Why this priority**: AC-1, the only acceptance item.

**Independent Test**: A song with sections verse (bars 1-8) and chorus (bars 9-16) and two candidates forked from its head:
candidate A rewrites the verse and the chorus, candidate B rewrites both too. Choosing A's verse bars and B's chorus bars gives one
preview whose result has A's verse notes, B's chorus notes and nothing else changed; accepting that preview writes exactly one
version and one decision; neither candidate changes.

**Acceptance Scenarios**:

1. **Given** two candidates of the same target and two parts with no shared bar and track, **When** the combined part is previewed, **Then** the preview's result equals taking the first part and then the second, and it lists the changes of each part.
2. **Given** that preview, **When** the person accepts it with its preview hash, **Then** one version and one decision are written; the decision names each candidate version, its content hash, its part and the preview hash.
3. **Given** two parts that share a bar on a shared track, **When** previewed, **Then** the preview shows an overlap naming the shared bars and tracks, and accepting it is refused with nothing written.
4. **Given** the accepted combined version, **When** the person undoes it, **Then** the head returns to the exact version before the acceptance (MG-1060).

### Edge Cases

- One part only: the result equals today's single-part acceptance byte for byte.
- A part that is not safe on its own (a conflict, a note moved outside, a held note, a chord dependency): the combined preview lists that part's problems and acceptance is refused.
- The target head moves between preview and acceptance: refused as stale, nothing written.
- A part touches locked material: refused as locked.
- Both parts from the same candidate: allowed (it equals one selection over both ranges) as long as they do not overlap.
- More than two parts: up to 8 parts, each from any candidate of the target.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): The person MUST be able to preview a combined acceptance of up to 8 parts, each a selection (tracks, bars, chords, sections) of one candidate of the same target.
- **FR-002** (AC-1): The combined result MUST equal applying the parts in the given order to the target head, and parts MUST NOT overlap (no shared bar on a shared track, and no two parts taking chords or sections in a shared bar); an overlap is listed as a problem naming the parts, bars and tracks, and blocks acceptance.
- **FR-003** (AC-1): Accepting the combined preview MUST write exactly one version and one approve decision, in one transaction, only when the confirmed hash equals the preview hash; the decision names every candidate, its content hash, its part and the preview hash; if that text would exceed the decision text limit (2000 bytes) the acceptance is refused before writing, never shortened.
- **FR-004**: The candidates MUST NOT change and MUST NOT be recorded as merge parents (as MG-508).
- **FR-005**: Every MG-508 refusal (unsafe part, stale target, locked material, read-only) MUST apply to the combined acceptance.
- **FR-006**: A single part MUST give the same result, hash and refusals as the existing single-part acceptance; stored decisions of single-part acceptances replay unchanged.
- **FR-007**: Undo after a combined acceptance MUST restore the exact previous version (MG-1060).

### Key Entities

- **Part**: candidate version, candidate content hash, selection.
- **Combined preview**: target, ordered parts, per-part problems, overlap problems, result content hash, difference from the target.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The verse-of-A plus chorus-of-B result has 100% of A's verse notes, 100% of B's chorus notes and 0 other changes; accepting writes exactly 1 version and 1 decision (test `backlog.mg_3359.ac01_verse_and_chorus_together`).
- **SC-002**: Overlapping parts, a stale head, a locked note and a wrong confirmed hash are each refused with 0 writes (same test).
- **SC-003**: A one-part combined preview equals the MG-508 preview hash; undo restores the exact old version (same test); the MG-508 tests still pass (rerun `^core\.selective_acceptance`).

## Assumptions

- The studio window's controls for choosing two parts are a separate split (MG-3359-gui); this feature is the Qt-free acceptance and its test.
- Parts are given by bars; the verse and chorus of the test are the bars of those sections in the target.
