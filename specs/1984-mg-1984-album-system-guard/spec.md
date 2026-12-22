# Feature Specification: Album bible guard with one repair turn

**Feature Branch**: `feat/r7-g147-album` (spec folder `specs/1984-mg-1984-album-system-guard`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1984 (album, system: guard; source CAP-0417, unit R-IDEA-31329; nearest MG-630, MG-1111). AC-1: guard
album bible one repair turn: keys, motifs, registers and names checked with one repair turn. Test
`backlog.cap_0417.ac01_guard_album_bible_one_repair_turn` [fail: unlimited repair turns, or no check of names].

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04).

- Q: Does the read-only command store or change anything? → A: No; it reads the stored album and its track songs and
  lists findings (outcome passed or findings), repair turns 0.
- Q: Are the findings ordered? → A: Yes: by track in album order, then check (key, motif, register, name), then item,
  so the output is deterministic.
- Q: What counts as a pitched part for the register check? → A: Every song part except drums and percussion roles and
  the percussion channel, as in the other album measures.

## User Scenarios & Testing *(mandatory)*

The actor is the system that receives an album candidate (its plan and the songs of its tracks), for example from a
model, and must keep it to the album bible before anything is stored.

### User Story 1 - Four checks and one repair turn (Priority: P1)

The guard checks the candidate's keys, motifs, registers and names against the bible. With no findings it passes.
With findings it allows exactly one repair turn: the findings go to the repair step, the returned candidate is checked
again, and the guard stops there whatever the second result.

**Why this priority**: An unbounded repair loop spends without limit; a missing check lets a candidate drift from the
bible silently.

**Independent Test**: `backlog.cap_0417.ac01_guard_album_bible_one_repair_turn` runs the guard with scripted repair
steps.

**Acceptance Scenarios**:

1. **Given** a candidate that meets the bible, **When** it is guarded, **Then** the outcome is passed and the repair
   step is never called.
2. **Given** a candidate with a wrong track key, **When** the repair step fixes it, **Then** the outcome is repaired,
   the step was called once, and the repaired candidate is the one returned.
3. **Given** a repair step that would fix the candidate only on a second call, **When** it is guarded, **Then** the
   outcome is failed_after_repair, the step was called exactly once, and the remaining findings are reported.
4. **Given** a candidate whose only defect is a song part name missing from the palette, **When** it is guarded,
   **Then** a names finding is reported.
5. **Given** a stored album, **When** the person runs the read-only bible check, **Then** the findings of the four
   checks are listed with no repair, and the album is unchanged.

### Edge Cases

- A track without a song: its key and motif are still checked; registers and part names are not read.
- An empty palette: part names are not checked (nothing to check against); motif names still are.
- A part whose instrument range is unknown: its register is not checked.
- Drum and percussion parts are not register-checked.
- A repair step that returns nothing: the outcome is failed_after_repair with the first findings.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (keys): each track's key MUST be one of the bible keys, and its song's key (when it has a song) MUST equal
  the track key. Keys are compared as keys, not as text: the same tonic pitch class (A# = Bb) and the same mode, with
  major = ionian and minor = aeolian, so "A# major" meets a "Bb major" bible key and "C ionian" meets "C major".
- **FR-002** (motifs): a motif a track names MUST be a bible motif.
- **FR-003** (registers): every note of a pitched song part MUST lie in the playable range of the part's instrument.
- **FR-004** (names): when the palette is non-empty, every song part name MUST be a palette part (case ignored); every
  motif name referenced MUST exist in the bible.
- **FR-005**: each finding MUST give the check (key, motif, register, name, and repair for FR-006), the track and the item, ordered by track
  (album order), check, then item.
- **FR-006**: a candidate with findings MUST get exactly one repair turn; the repaired candidate is checked again and
  never repaired a second time. The recheck uses the original candidate's bible, never one the repair returns, and the
  repair MUST keep the same tracks (the same track ids in the same order) and a song for every track that had one; a
  repair that changes the bible or the tracks, or drops a song, gives `repair` findings and failed_after_repair. Outcomes: passed, repaired, failed_after_repair; the number of repair turns used is
  reported (0 or 1).
- **FR-007**: the repair step is supplied by the caller; this feature calls no provider and spends nothing.
- **FR-008**: a read-only command reports the findings of a stored album with no repair (repair turns 0); the album is
  unchanged. Offline, deterministic; no metric registry row.

### Key Entities

- **Candidate**: an album plan with the songs of its tracks.
- **Finding**: check, track, item, message.
- **Guard result**: outcome, repair turns, first findings, final findings, final candidate.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every test case the repair step is called at most once.
- **SC-002**: Each of the four checks is caught by at least one planted defect; the part-name-only defect is caught.
- **SC-003**: The fix-on-second-call repair step gives failed_after_repair with one call.
- **SC-004**: The read-only check leaves the album head unchanged and is byte-identical on rerun.

## Assumptions

- The album bible (keys, motifs, palette) and the instrument ranges exist (MG-618 profiles) and are reused unchanged.
- Callers that use a model as the repair step keep their own consent, budget and no-resend rules.
