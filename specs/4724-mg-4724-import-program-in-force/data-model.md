# Data model: program reading v2 (MG-4724)

## RoleReading (existing enum, one value added)

| Value | Name | Who uses it | Change |
|---|---|---|---|
| ProgramV1 | `program_v1` | every reader by default | none (song and report byte-identical, warning text included) |
| NamesV2 | `names_v2` | the studio window's own import | none (fallback stays v1, warning text unchanged) |
| ProgramV2 | `program_v2` | callers that name it (contract) | new |

## Track port (existing, MG-3591)

- `port(track)`: the data byte of the track's first FF 21 meta event with one data byte, else 0.

## Shared program list (v2, computed per import, not stored)

- Key: (port, channel byte), channel byte 0..15 except 9 (channel 10).
- `changes[key]`: every program change on that channel in file tracks with that port, as (tick, file track index, event
  index, program), sorted in merged order (tick ascending, file track index ascending, event index ascending).
- Known limit: a set-up track without a port meta event is port 0 and sets nothing for tracks on port 1.

## Part program under program_v2

- `firstNote`: the part's earliest note-on with velocity > 0 (tick); a part without notes has none.
- `own`: the last program change on the part's channel in the part's own file track with "tick <= firstNote".
- `shared`: the last entry of `changes[(port, channel)]` with "tick <= firstNote" (so the later one wins at equal ticks; a
  change at `firstNote`'s tick counts whatever its order against the note-on).
- A part with notes, channel not 10: program = `own` if present, else `shared` if present, else its v1 program (0).
  Channel 10 and parts without notes keep their v1 program.
- Role: a role mark wins; else `inferRole(channel, program)`; under v2 a part with no notes whose program-inferred role
  is bass gets `other` instead (report-b N3: never a mark; empty lanes have their own path).
- Name: a part whose file track has no name is named after its final role (v2; v1 unchanged).
- Export: the part's program is written as its channel's initial program, as today for any part program (FR-007a).
- `tracksWithoutProgram`: a part is listed only when it took no program under v2 and has no program change of its own.

## Bass-by-register warning

- Code: `import.bass_from_register` (unchanged).
- Text under `program_v1` and `names_v2`: today's, exactly. Under `program_v2`: the contract text.
- The register guess never takes a part on channel 10, with program 47 or with program 112 or above (unchanged rule,
  applied to the program the reading gave).

## Pinned v1 output (test constants)

- Per planted file and per reading in {`program_v1`, `names_v2`}: SHA-256 of the exported canonical MIDI, and SHA-256 of
  a canonical text of the whole import report (warnings: code, text, track, tick; tracksWithoutProgram; sourceTracks;
  namedRoles; drumNamesOffChannel10) and of each part's role, program, channel and name. Captured on the unchanged base.

## Smoke record (committed, in this folder)

- `smoke.md`: SHA-256 of the R261 list, the commit and binary hashes, per reading the SHA-256 of the combined output,
  counts (songs, parts, parts whose import role differs, metric values that differ, name-decided role changes: names that
  give a role other than drums under the MG-4177 track-name rule), and the
  full list of differences by song id, part and value. It states that none of the files holds a program change, so it is
  a smoke check. No song, chart, score or per-title metric is committed.
