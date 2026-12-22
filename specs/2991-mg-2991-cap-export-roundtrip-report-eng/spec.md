# Feature Specification: Export round-trip report (MG-2991)

**Feature Branch**: `feat/r7-g032-export` (spec folder `specs/2991-mg-2991-cap-export-roundtrip-report-eng`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger row MG-2991 (new capability export | roundtrip-report; group R7-G032, owner decisions 311 and 323). AC-1:
diagnostics list losses; recovery keeps expressive intent; oracle: pass when that holds; a planted run where it does not
must be rejected (source ask CX011-0069, pending amend).

## Current state

- The export report (MG-648) lists what each file cannot carry, as the exporter sees it. MG-2117 reads a score back and
  lists note, tie, dynamics, tempo, articulation and controller losses. MG-2319 adds the interchange level (with read-back
  counts) and keeps performed onsets in the score. Nothing yet reads the MIDI file back, and nothing says whether what comes
  back still means the same musically (the expressive intent).
- The legato text that MG-2319 writes has no end mark, so a reader cannot tell where the legato stops.

## Clarifications

### Session 2026-12-21

- Q: Does a known loss (for example velocities written as eight levels) make intent fail? → A: No. Losses are listed in the diagnostics; intent fails only when one of the three checks fails on matched notes.
- Q: Which onsets count for the MIDI file, given MIDI holds exact ticks? → A: The same check applies to both files; the MIDI file is expected to keep every onset exactly.
- Q: Which articulations are compared? → A: staccato, accent, tenuto, marcato and legato; any other articulation value the song holds is compared too and reported by name.
- Q: How does the test reject a planted broken score? → A: The core report also takes score text in place of the exporter's output (a test seam); the test removes the attack attributes or the dynamics marks from the written score and expects `onsets` or `loudness_order` to fail.
- Q: Where does the CLI print the result? → A: One line "round-trip: score intent kept|not kept, midi intent kept|not kept" after the export lines; the report file holds the detail.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One report of what a round trip loses and keeps (Priority: P1)

A musician who exports a song with the round-trip report gets one more file in the package. For the score and for the full
MIDI file it lists every loss found by reading the file back (what, where: part and bar), and says, for each file, whether
the song read back still keeps its expressive intent: where notes are played (onsets), which notes are louder than their
neighbours (loudness order), and how notes are played (articulations).

**Why this priority**: it is the capability asked for: diagnostics plus a yes/no on intent, per file.

**Independent Test**: export a planted expressive song with the report; the report lists the known losses of each file
and says intent kept for both files.

**Acceptance Scenarios**:

1. **Given** a song with off-grid onsets, rising and falling velocities and staccato, accent and legato notes, **When** it is
   exported with the report, **Then** the score's and the MIDI file's diagnostics list their losses (for example the
   velocities the score cannot carry exactly) and both say intent kept, with the three checks each true.
2. **Given** an export without the option, **When** it is written, **Then** no round-trip report is written and every
   other file is byte-identical to an export of the same build with the option (MIDI bytes as before this feature).

---

### User Story 2 - A broken export is caught (Priority: P1)

If an export writes away expressive content (for example the performed onsets or the dynamics are not written), the report
says intent not kept and names the check that failed and the first place it failed.

**Independent Test**: run the report over a planted broken score (offsets or dynamics removed); intent is not kept and the
failing check is named with its part and bar; the test rejects it.

**Acceptance Scenarios**:

1. **Given** a score without the performed offsets, **When** the report reads it back, **Then** `onsets` fails with the first
   moved note's part and bar.
2. **Given** a score without dynamics marks, **When** the report reads it back, **Then** `loudness_order` fails.

---

### User Story 3 - Legato comes back from the score (Priority: P2)

The score marks where a legato run ends (the standard text "ord."), and reading the score back gives exactly the legato
notes of the song again.

**Acceptance Scenarios**:

1. **Given** two legato runs separated by a normal note, **When** the score is written and read back, **Then** the read-back
   notes are legato exactly where the song's were.

### Edge Cases

- A song without notes: the report lists no loss and says intent kept (nothing to keep).
- Drum parts: articulation and loudness checks apply; onsets too.
- Loudness order compares consecutive onsets of a part by their loudest note; pairs within one dynamics level are not compared.
- Notes the read-back cannot match (missing) are losses; the intent checks use only matched notes, and a missing note
  is reported as a loss, not as an intent failure.
- A muted track left out with exclude-muted is compared as the export saw it (the heard song).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With the round-trip option, the export MUST write `roundtrip_report.json` holding, for `score.musicxml` and
  `full_composition.mid`, the read-back result, the diagnostics (kind, part, bar, detail) and the intent block.
- **FR-002**: The intent block MUST hold three checks, `onsets`, `loudness_order` and `articulations`, each with `carried`,
  `kept` and, when not kept, the count of differing notes and the first place (part, bar). A check is `carried: false` when the
  format cannot hold that content at all (a MIDI file holds no articulation); it is then listed as a loss and does not count.
  `kept` overall is true only when every carried check is kept.
- **FR-003**: `onsets` is kept when every matched note starts at the song's tick; `loudness_order` when every pair of
  consecutive onsets of a part whose loudest song velocities fall in different dynamics levels (the eight levels ppp..fff of
  MG-1266) is read back louder or softer in the same direction (equal read-back velocities count as not kept); `articulations` when every matched note has the song's articulation.
- **FR-004**: Notes are matched by part, pitch and nearest start within a 1/32 note; unmatched notes are listed as losses.
- **FR-005**: The score MUST write the text "ord." at the first non-legato voice-1 onset after a legato run; the score
  reader MUST give voice-1 notes from a "legato" text up to the next "ord." text the legato articulation.
- **FR-006**: Without the option nothing changes: no new file; all other bundle bytes identical; MIDI bytes never change.
- **FR-007**: The report MUST be deterministic (same song, same bytes) and hold no path or time stamp.
- **FR-008**: CLI `midigenesis export ... --roundtrip-report` sets the option.
- **FR-009**: Test `backlog.cap_export_roundtrip_report.ac01` MUST pass on the planted song and reject planted broken
  scores (offsets removed, dynamics removed).

### Key Entities

- **Round-trip report**: schema `midigenesis.roundtrip_report` version 1; files (target, read_back ok/error, notes, kept,
  diagnostics, intent).
- **Intent check**: name, kept, differing, first part and bar.

## Success Criteria *(mandatory)*

- **SC-001**: On the planted song, both files say intent kept and list at least one known loss each.
- **SC-002**: Each planted broken score fails the named check (2 of 2 rejected).
- **SC-003**: Legato read back equals the song's legato for 100% of the planted notes.
- **SC-004**: 0 bytes differ in exports without the option.

## Assumptions

- The MIDI read-back uses the product's own MIDI opener; notes are matched per track in export order.
- Velocity values themselves are not intent: the score writes eight levels, so only their order counts.
- The report is opt-in so that bundle manifests of existing exports keep their bytes.
