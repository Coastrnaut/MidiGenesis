# Feature Specification: _overlap tracks no longer split lanes on export

**Feature Branch**: `feat/mg-3742-3764-export`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-3764 (Music suggestion batch 4, owner decision 306; MS-35 from Music's writing test drive, S10).
Acceptance: AC-1 a planted lane with two overlapping notes exports as one track. AC-2 the summary names any opt-in split.

## Background

`midigenesis mgl decompile SONG.mgproj|SONG.mid` turns a song into an editable MGL plan. Since MG-665, a note that
starts while an earlier note of the same pitch on the same track still sounds is moved to an extra plan track named
`<track>_overlap`, so nothing is lost. Music found that generated songs give several such tracks (guitar_overlap,
brass_overlap, three strings_overlap ...): a songwriter who wants to mute or swap "the strings" has to find four tracks.
A MIDI player cannot sound two notes of one pitch on one channel at once anyway; the MIDI export already shortens the
earlier note (`export_drop: same_pitch_overlap`). Planted fixtures only.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: What happens by default to a same-pitch overlap on one track? → A: the earlier note is shortened to end where the
  later note starts; both stay on the track. When both start at the same tick, the earlier one in the song's note order
  is left out (it would last zero ticks) and the later one keeps its length.
- Q: How is it reported? → A: one warning per kind, as the decompiler's other reports: `mgl.decompile.overlap_trimmed`
  ("<n> same-pitch overlapping note(s) were shortened to end where the next note of that pitch starts") and
  `mgl.decompile.overlap_merged` ("<n> note(s) starting with another note of the same pitch were left out"), each with
  the first note's score path and the hint "use --overlap-lanes to keep them on separate <track>_overlap tracks".
- Q: How does a person keep today's behaviour? → A: `mgl decompile ... --overlap-lanes` keeps the MG-665 split; its
  existing note `mgl.decompile.overlap` names every split track ("... moved to overflow lane track(s) guitar_overlap,
  brass_overlap"), which is the summary of AC-2.
- Q: Which entry points change? → A: only the `mgl decompile` command. Internal users of the decompiler (the AI verb
  layer, the metamorphic harness and its round-trip checks) keep the lossless MG-665 split, so their results and
  pinned outputs are unchanged.
- Q: Does a project whose own plan still gives the song change? → A: no; that plan is returned as it is (MG-1398).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One track per lane (Priority: P1)

A songwriter decompiles a song with same-pitch overlaps and gets one plan track per original track.

**Independent Test**: decompile a planted song whose one track has two overlapping notes of one pitch.

**Acceptance Scenarios**:

1. **Given** a planted track with C4 0..960 and C4 480..1440, **When** it is decompiled, **Then** the plan has one
   track for it (no `_overlap` track), the first note lasts 480 ticks, the second 960, and standard error has one
   `mgl.decompile.overlap_trimmed` warning counting 1.
2. **Given** two notes of one pitch starting together, **When** decompiled, **Then** one note is kept and
   `mgl.decompile.overlap_merged` counts 1.

### User Story 2 - Opt-in split, named (Priority: P2)

**Acceptance Scenarios**:

1. **Given** the planted song, **When** it is decompiled with `--overlap-lanes`, **Then** the plan has the extra
   `<track>_overlap` track and the `mgl.decompile.overlap` note names it.

### Edge Cases

- A song without same-pitch overlaps: the plan is byte-identical with and without `--overlap-lanes`, and no new
  diagnostic appears.
- An earlier long note containing a later short note: the earlier note ends at the later start; its tail after the later
  note is not kept (reported by the count).
- Other notes, controllers, pitch bends, sections and harmony are unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mgl decompile` MUST, by default, keep every track's notes on that track by shortening or leaving out
  same-pitch overlapping notes as in Clarifications, and MUST write no `_overlap` track.
- **FR-002**: Each shortened and each left-out note MUST be counted in the two warnings of Clarifications.
- **FR-003**: `--overlap-lanes` MUST give exactly today's MG-665 result, with the overlap note naming each split track.
- **FR-004**: A song without same-pitch overlaps MUST give the same plan as before.
- **FR-005**: The decompiler's library default and every internal caller MUST keep the MG-665 split.
- **FR-006**: The `mgl` usage text MUST name `--overlap-lanes`.

### Key Entities

- **Same-pitch overlap**: two notes on one track with one pitch where the later starts before the earlier ends.

## Success Criteria *(mandatory)*

- **SC-001**: The planted song decompiles to a plan with 0 `_overlap` tracks and an overlap_trimmed count of 1 (AC-1).
- **SC-002**: With `--overlap-lanes` the plan has 1 `_overlap` track and the summary note names it (AC-2).
- **SC-003**: A song without overlaps gives byte-identical plans with and without the flag.
- **SC-004**: The existing decompiler and round-trip tests pass unchanged.

## Assumptions

- Tests: `cli.mgl_decompile_overlap` (a deterministic song made by the test with `generate --preset funk --seed 7
  --bars 40 --project`, Music's S10 reproduction, which has same-pitch overlaps on several tracks; no delivered song) and
  a planted two-note case added to the Qt-free check `mgl.r6_decompile_overlap_lossless`
  (tests/core_standalone/mgl_r6_decompile_overlap_check.cpp), the planted track of AC-1 built directly as a song. An MGL plan cannot hold such an overlap (`mgl.patch.overlap`), so the planted song is built
  in the unit test.
- The generator's own same-pitch overlaps (Music's preferred root fix) are not changed here.
