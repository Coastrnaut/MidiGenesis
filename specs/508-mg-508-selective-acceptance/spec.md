# Feature Specification: MG-508 Selective acceptance

**Feature Branch**: `worktree-agent-ac3a196cae6b5c601` (spec directory `508-mg-508-selective-acceptance`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-508 Selective acceptance: Stage subset of candidate changes by track/bar with dependency checks. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Refuse unsafe partial patch; preview exact result. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 4 (preview overlays read-only until an approved patch; compare before/after),
section 5 (three-way diff from the common ancestor with stable ids; no automatic merge of conflicting notes, harmony,
plan or locks; one compare-and-commit path) and section 6 (accept/reject/revise per region). Builds on MG-384
(selective three-way merge by tracks and region), MG-385 (conflict contract), MG-388 (candidate verification) and MG-507
(candidate selection).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Is a preview saved? → A: No. It is recomputed deterministically from the candidate, the target head and the
  selection; nothing is written until acceptance. The person's session holds it.
- Q: Should the candidate become a merge parent of the accepted version? → A: No. Only part of it was taken; a merge
  parent would make later merges treat the whole candidate as already merged. The decision text records the partial
  origin (candidate id, content hash, selection, preview hash) instead.
- Q: Which decision and change kind? → A: Change kind `approval` by the person with an `approve` decision and the
  candidate's provider label (MG-378), in the same transaction as the version.
- Q: How is "exact result" demonstrated? → A: The accepted version's content hash equals the preview hash, and the
  previewed score equals an independent oracle built by applying only the chosen changes to the current song.
- Q: How are bars mapped to time? → A: Through the candidate's own meter map (1-based inclusive bars to the half-open
  tick range [start of first bar, start of the bar after the last)).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Take part of a candidate (Priority: P1)

After comparing, the musician likes the assistant's bass in bars 1-2 but not the rest. They choose the Bass track and
bars 1-2, see exactly what the song would become, and accept only that.

**Why this priority**: Core outcome; whole-candidate acceptance (MG-388) is too coarse for real musical work.

**Independent Test**: Preview a track/bar subset of a candidate; nothing is written; the previewed result equals an
independent expectation (current song plus only the chosen changes); accepting writes exactly that result as one new
version with a recorded decision naming the candidate, its content identity and the selection.

**Acceptance Scenarios**:

1. **Given** a candidate changing Bass in bars 1-2 and 5, **When** the person previews Bass bars 1-2, **Then** the preview
   lists the two changes and the exact resulting version, and the song is unchanged.
2. **Given** that preview, **When** the person accepts it, **Then** one new version exists whose content identity equals the
   preview's, with an approval decision naming the candidate, its content identity and "bars 1-2".
3. **Given** a partial acceptance, **Then** the candidate itself is unchanged and the rest of it (e.g. bar 5) can still be
   previewed and accepted later.

---

### User Story 2 - Unsafe partial patches are refused (Priority: P1)

The system refuses (with plain reasons) any partial selection that would leave the song inconsistent or change more or
other material than chosen.

**Independent Test**: Each unsafe case yields a preview marked unsafe with its reason; acceptance is refused and nothing
is stored.

**Acceptance Scenarios**:

1. **Given** a candidate that moves a note from bar 3 to bar 7, **When** only bar 3 is selected, **Then** the preview is
   unsafe ("moved outside the selection").
2. **Given** a candidate that changed the chord of bar 5 and its bass notes, **When** bar 5 is selected without chords,
   **Then** the preview is unsafe ("chord dependency"); selecting chords too makes it safe.
3. **Given** a candidate note on a new track that is not selected, a change to locked material, or a change both sides made
   differently, **Then** the preview is unsafe ("conflict").
4. **Given** a selection containing no candidate change, **Then** the preview is unsafe ("nothing to take").

---

### User Story 3 - Accept exactly what was previewed (Priority: P2)

Acceptance is refused when the result to accept is not the previewed one, or the song changed after the preview.

**Acceptance Scenarios**:

1. **Given** a preview, **When** the person confirms with a different result identity, **Then** acceptance is refused.
2. **Given** a preview, **When** the song changed meanwhile, **Then** acceptance is refused as stale and nothing is written.

### Edge Cases

- Whole-song selection (no bars) with every track: equivalent to staging the whole candidate, still with dependency checks.
- Bars beyond the song's length: nothing to take.
- Candidate prepared on an older song version: the three-way base is the common ancestor; the person's later edits are
  kept unless they conflict.
- Track ids that do not exist in the candidate, bars below 1 or reversed: invalid selection.
- Notes that start inside the selection but sustain past its end are taken whole (a note belongs to the bar it starts in).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to select a subset of a candidate's changes by tracks (any number, default all) and an
  inclusive bar range (default whole song), optionally including chord and section changes in those bars.
- **FR-002**: The system MUST compute a preview without writing anything: the exact resulting version (content identity), its
  difference from the current song, the list of taken changes and every safety problem.
- **FR-003**: The preview MUST mark as unsafe: conflicts (both changed, locked material, a note whose new track is not
  selected, plan changes), a taken note the candidate moved outside the selected bars or tracks, notes taken without a
  chord the candidate changed in the same bars (chords not selected), and an empty selection.
- **FR-004**: Acceptance MUST be refused while the preview is unsafe, when the confirmed result identity differs from the
  preview, when the song moved (stale) and when locked material would change.
- **FR-005**: A safe acceptance MUST write exactly the previewed version as one new version with an approval decision naming
  the candidate version, its content identity, the selection and the preview identity, in one transaction.
- **FR-006**: Partial acceptance MUST NOT mark the candidate as merged (the remaining changes stay available) and MUST NOT
  change the candidate.
- **FR-007**: Only the person may accept; previews may be computed on read-only workspaces.
- **FR-008**: The studio MUST offer selecting tracks and bars, previewing (Alt+P) and accepting (Alt+A) from the keyboard, with
  the preview and problems as text.

### Non-functional Requirements

- **NFR-001**: Core logic is Qt-free and network-free; all writes go through the workspace commit path; no schema migration.
- **NFR-002**: Reuse the MG-384 merge and MG-388 verification; no second merge implementation.
- **NFR-003**: Decision text carries ids, hashes and bar/track numbers only.
- **NFR-004**: Evidence (red log, Release build, targeted tests, Qt-free core build) under `.autonomy/evidence/MG-508/`.

### Error states

| Situation | Code | Stored |
|---|---|---|
| Bars reversed or below 1; unknown track | `cand.partial.selection` | nothing |
| Candidate not verifiable / other content | `ws.promote.*`, `ws.service.revision` | nothing |
| Accept an unsafe preview | `cand.partial.unsafe` | nothing |
| Confirmed identity differs from preview | `cand.partial.preview` | nothing |
| Song changed since preview | `ws.service.stale` | nothing |
| Locked material | conflict in preview; `ws.service.locked` at commit | nothing |
| Other branch than the preview's target | `ws.bridge.branch` | nothing |

### Key Entities

- **Acceptance selection**: tracks, bar range, chords/sections flags.
- **Selective preview**: target, candidate identity, exact resulting version and identity, difference, taken changes,
  problems (kind, item, reason).
- **Partial acceptance decision**: approval decision naming candidate, content identity, selection and preview identity.

### Non-goals

- Note-by-note picking (bars and tracks only); resolving conflicts inside this flow (MG-385 merge dialog does that).
- Changing or deleting the candidate; any provider request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of tested safe previews the accepted version's content identity equals the preview identity and the
  previewed music equals an independently computed expectation.
- **SC-002**: 100% of the listed unsafe cases are refused with nothing stored.
- **SC-003**: After a partial acceptance, the remaining candidate changes can still be previewed and accepted.
- **SC-004**: A partial acceptance takes at most three primary actions (select, preview, accept).

## Assumptions

- A note belongs to the bar its start lies in (same rule as MG-384).
- The chord dependency rule is a conservative heuristic: notes taken in bars where the candidate changed the chord need
  the chord too; the person can include chords explicitly.
- The approval decision (not a merge parent) records the partial origin, so a later full promotion still sees the rest.
