# Feature Specification: Exported MIDI carries the chart's SOUND programs

**Feature Branch**: `feat/mg-3742-3764-export`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-3747 (Music suggestion batch 3, owner decision 306; MS-18 from Music's test drive finding F#15;
groups with MG-3742). Acceptance: AC-1 a planted chart with 3 SOUND programs exports 3 tracks each starting with the
matching Program Change. AC-2 with the opt-out no Program Change is written and the summary says so. AC-3 a chart
without SOUND lines exports byte-identically to today.

## Background

A chart declares instrument sounds with `SOUND <lane> <program> [vol=..]` lines (for example `SOUND BASS 33`). The
chart reader checks them and then drops them, so the exported MIDI names no program on any track and a General MIDI
player plays every track as piano. Music found this on every delivered song (22-27 tracks, no program). The REAPER
route assigns sounds by track name and is not affected. Planted fixtures only.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: Which exports write the programs, and by default? → A (lead decision after the targeted tests, reversible):
  `midigenesis midi-export FILE.mgchart --dialect D --out F.mid --sound-programs` writes them; without the flag the
  export is unchanged. The ledger asks for programs by default with an opt-out, but the plain `midi-export` bytes are
  each chart's MIDI identity across the factory (post, parity, reprove), `suggest` batch and the review scripts
  (cli.factory_post, cli.factory_parity, cli.factory_reprove, cli.suggest_batch and cli.morph_score_batch failed with
  default-on). Turning the default on needs those paths to agree first; that is a follow-up id for the lead/owner. The
  MCP tool `chart.export_midi` keeps the CLI's default bytes (MG-3634 parity); factory delivery, reproof, rebuild and
  other internal compiles are unchanged.
- Q: Where does each program go? → A: one Program Change at tick 0 of the lane's track, right after the track name, on
  the lane's channel; the same place a CHART 3 `LANE ... program=` line uses (MG-3714).
- Q: Which program wins when several apply? → A: a `LANE ... program=` line, then the lane's own last `SOUND <lane> N`
  line, then for drum lanes the last `SOUND KIT N` line. A SOUND line with only `vol=`/`pan=`/`rev=`/`cho=` gives no
  program.
- Q: What if two tracks on one MIDI channel get different programs? → A: both are written as declared, and the export
  prints one warning per shared channel on standard error:
  `warning chart.sound.shared_channel: tracks <A> and <B> share channel <N> with programs <x> and <y>; a player uses one
  program per channel`. It counts as a warning (MG-3742 summary, `--strict-warnings`).
- Q: What does the summary say? → A: the `midi-export:` summary line (MG-3742) gains ` programs=<n>` (tracks written
  with a program, LANE programs included; 0 without `--sound-programs` when no LANE program applies). Standard error
  lists the tracks: `programs: <track name>=<program>; ...`, and nothing when no program is written.
- Q: What does the summary say when no SOUND line has a program? → A: ` programs=0`, and nothing about programs on
  standard error.
- Q: Does `--reader-check` (writes no MIDI) change? → A: no; its report, including `midi_sha256`, stays the reader's
  program-free bytes, as other internal compiles (FR-007). It is a reading check, not an export.
- Q: What about the CHART 3 warning "SOUND writes nothing into the MIDI"? → A: when the export writes a SOUND line's
  program, that line's warning is not printed (it would be false); without `--sound-programs` or for a SOUND line
  without a program it stays.

- Q: Can `suggest --reference-midi` (and the review scripts that call it) still read an export that carries programs?
  → A: yes; a reference that differs from the program-free compile only by the SOUND programs is accepted and scored
  as the program-free export, so every score is unchanged (found by the cli.chart_accept / chart_score_batch /
  chart_velocity_official guards after the default changed).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Programs in the exported MIDI (Priority: P1)

A musician opens an exported chart in any General MIDI player and hears the declared instruments.

**Why this priority**: the reported problem; every track plays as piano today.

**Independent Test**: export a planted chart with `SOUND BASS 33`, `SOUND EP 4`, `SOUND CLAV 7`; read the tracks.

**Acceptance Scenarios**:

1. **Given** the planted chart, **When** it is exported with `--sound-programs`, **Then** the BASS, EP and CLAV tracks
   each start with a Program Change of 33, 4 and 7 on their channel, and no other track has one.

### User Story 2 - Program-free by default (Priority: P2)

A REAPER user who assigns sounds by track name, and every pipeline that pins the export's bytes, keeps program-free
files.

**Acceptance Scenarios**:

1. **Given** the planted chart, **When** it is exported without `--sound-programs`, **Then** no track has a Program
   Change and the summary has `programs=0`.

### User Story 3 - Charts without SOUND lines unchanged (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a chart without SOUND lines, **When** it is exported with and without `--sound-programs`, **Then** both files
   equal the bytes written before this feature (a pinned hash in the test).

### Edge Cases

- `SOUND KIT 16`: every drum lane track gets program 16, with or without notes (all tracks of the dialect are written,
  empty ones included). Drum lanes are the dialect's fixed drum lane list (funk: KICK, SNARE, HATS, CYM, TOMS, CONGA,
  PERC; industrial: its own list), not lanes moved to channel 10 by a LANE line.
- A LANE line with `program=` and a SOUND line for the same lane: the LANE program is written once.
- `SOUND BASS vol=90` (no program): no Program Change for BASS.
- Two pitched lanes sharing a channel with different programs: both written, one shared-channel warning.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The chart export with `--sound-programs` MUST write one Program Change at tick 0 for each track whose lane
  has a program by the precedence of Clarifications.
- **FR-002**: Without `--sound-programs` the chart export MUST write no Program Change from SOUND lines (LANE line
  programs are part of the chart's MIDI map and stay).
- **FR-003**: A chart without SOUND programs MUST export the same bytes as before.
- **FR-004**: The MCP `chart.export_midi` tool MUST give the same bytes as the CLI export without `--sound-programs`.
- **FR-005**: The summary line and standard error MUST state the programs written or that none were (Clarifications).
- **FR-006**: Two tracks sharing a channel with different written programs MUST give one shared-channel warning per
  channel.
- **FR-008**: `suggest --reference-midi` MUST accept a reference exported with SOUND programs and give the same scores as for the program-free export.
- **FR-007**: Factory delivery, reproof, rebuild and every other internal compile MUST keep their bytes.

## Success Criteria *(mandatory)*

- **SC-001**: For the planted 3-SOUND chart, exactly 3 tracks start with the matching Program Change (AC-1).
- **SC-002**: Without `--sound-programs`, 0 Program Changes and the summary says `programs=0` (AC-2 as decided).
- **SC-003**: A chart without SOUND lines has the pinned pre-feature hash with and without `--sound-programs` (AC-3).
- **SC-004**: The MCP and CLI exports of the parity fixture stay byte-identical.

## Assumptions

- Test name: `cli.chart_sound_programs`; the MCP parity is covered by the existing `mcp.chart_cli_parity`.
- Program numbers are the chart's 0..127 values written as is (General MIDI program = value + 1 in player menus).
