# Feature Specification: Album hook links between tracks, above chance

**Feature Branch**: `feat/w1-g027-album` (spec folder `specs/1879-mg-1879-album-researcher-create`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1879 (album, researcher: create; source CAP-0353, units R-IDEA-43310, R-IDEA-43717). AC-1: A link is a
non-bible motif from one track found in another by the album motif-map detector, above its chance baseline. Each link
lists both tracks, bars and form. A planted album where song 3 quotes song 1's hook reports that link; an album with
none reports none.

## Clarifications

### Session 2026-12-18

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04), recorded as a lead-reviewable
decision.

- Q: Where do the non-bible motifs come from? → A: Each album track's own hooks: melodic figures of six notes (the
  album fingerprint unit, unchanged by transposition and tempo) that recur at least twice in that track's song, most
  frequent first (then earliest), at most four per track. Figures equal to a bible motif's figure are held out.
- Q: What does "found ... above its chance baseline" mean? → A: The album motif-map detector finds at least one whole
  use (not a fragment) of the hook in the other track's song, in any of its forms (prime, inverted, retrograde), and
  marks that song found above chance (its chance rate is at most the detector's song threshold, 5%).
- Q: What places does a link list? → A: The source: album track id, track name and bar range of the hook's first
  statement. The target: album track id, track name, bar range and form of the first whole use (album order, then
  earliest). Bars are 1-based.
- Q: Is a command added? → A: No; a core reading with canonical JSON that the album measurements and a later command
  can call.

## User Scenarios & Testing *(mandatory)*

The user is the researcher studying how the tracks of an album share material beyond the declared bible motifs, for
example a chorus hook of track 1 that comes back in track 3.

### User Story 1 - Links between tracks (Priority: P1)

**Why this priority**: it is AC-1.

**Independent Test**: a planted three-song album where song 3 quotes song 1's hook (transposed) reports exactly that
link with both tracks, bars and form; an album whose songs share no figure reports no link.

**Acceptance Scenarios**:

1. **Given** song 1 states a six-note hook twice and song 3 states it once (transposed up a fourth), **When** the links
   are read, **Then** one link from track 1 to track 3 is reported, form prime, with track 1's bars and track 3's bars.
2. **Given** three songs with no shared figure, **Then** no link is reported.
3. **Given** song 1's hook is also a bible motif, **Then** it is held out and no link is reported for it.
4. **Given** song 3 states song 1's hook upside down, **Then** the link is reported with form inverted.

### Edge Cases

- A song with no figure recurring twice has no hooks; it can still be the target of another track's hook.
- A track missing its song (not measured) is neither a source nor a target, and is listed as not measured.
- A hook found in its own song only is no link.
- A link is never reported from a song to itself.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each measured album track's hooks MUST be the six-note figures that recur at least twice in its song
  (most occurrences first, then earliest start), at most four, with figures equal to a bible motif figure held out and
  counted.
- **FR-002**: Each hook MUST be searched in every other measured song by the album motif-map detector, in its three
  forms, with that detector's chance baseline.
- **FR-003**: A link MUST be reported when the target song has at least one whole use of the hook and the detector marks
  it found above chance.
- **FR-004**: Each link MUST list the source track id, track name and bars of the hook's first statement, and the target
  track id, track name, bars and form of its first whole use.
- **FR-005**: The reading MUST be Qt-free, offline, seeded and deterministic, with canonical JSON (schema
  `mg.album.hook_links/1`) that states similarity against chance, not a quality judgement or a finding of copying.

### Key Entities

- **Hook**: source track, figure, notes, occurrences in its own song, bars of the first statement.
- **Hook link**: hook, source place, target place (track, bars, form), target chance rate.

## Success Criteria *(mandatory)*

- **SC-001**: The planted album reports exactly one link (track 1 to track 3); the album with none reports zero links.
- **SC-002**: The inverted quote is reported with form inverted; the bible hook is held out (zero links, one held out).
- **SC-003**: The same album read twice gives byte-identical JSON.

## Assumptions

- The album fingerprint figure (six notes) and the motif-map detector (MG-703) are reused as they are.
- Carried row MG-1880 AC-1 (continuity metric percentile against the permutation baseline) is out of scope.
