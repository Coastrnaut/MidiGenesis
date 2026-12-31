# Contract: role reading `program_v2` (MG-4724)

Extends the MG-4177 contract (`specs/4177-mg-4177-import-role-from-own-names/contracts/role-reading.md`, not edited);
this file is the current reader list for `program_v2`. Revised after J4724.

## Reading names

`program_v1` (default everywhere), `names_v2` (studio window import only), `program_v2` (new; only where named below).

## Rule under `program_v2`

Each part with notes, not on channel 10, takes the program in force at its own first note: the last program change on
its channel in its own file track at or before that tick; else the last one on its (port, channel) in any file track in
merged order (tick, then file track, then event) at or before that tick, so the later one wins at equal ticks; else
program 0. Channel 10 and parts without notes keep their `program_v1` program. A part with no notes whose role inferred
from its program would be bass gets `other` instead; a role mark and an empty lane's name role still win; a nameless
such part is named after its final role. The program taken is the part's stored and exported program. The role follows from channel and program as under `program_v1`; channel 10 is drums; a
role mark wins; program changes are kept as events at their ticks exactly as under `program_v1`. The port of a file track
is its first port meta event, else 0 (MG-3591); known limit: a set-up track without a port meta event sets nothing for
tracks on port 1. See data-model.md.

## Command line

| Command | Option | Values | Default | Bad value |
|---|---|---|---|---|
| `midigenesis analyze FILE` | `--role-reading` | `program_v1`, `program_v2` | `program_v1` | usage exit code; error text `--role-reading must be program_v1 or program_v2` |
| `midigenesis_ws import FILE --into DIR` | `--role-reading` | `program_v1`, `program_v2` | `program_v1` | same, nothing written |

The option has no effect on non-MIDI inputs. Nothing about the reading is stored in the song, workspace or history.

## Library

- `ImportOptions::roleReading`, `OpenOptions::roleReading`: `RoleReading::ProgramV2` allowed.
- `analysis::openSongForAnalysis(path, notes, warnings, reading = RoleReading::ProgramV1)`.
- `roleReadingName(ProgramV2) == "program_v2"`; `parseRoleReading("program_v1"|"program_v2")`; any other text gives none.

## Warning `import.bass_from_register`

Code unchanged.

- `program_v1` and `names_v2`: today's text exactly: `track '<t>' plays one low note at a time, and no track has a bass
  program; it is imported as the bass`.
- `program_v2` (proposed; owner wording): `track '<t>' plays one low note at a time, and no track is a bass by its
  program under program_v2 (the program in force at each part's first note); it is imported as the bass by register`.

The opening words are the same under every reading, so `tests/cli/open_notes.cmake` (which matches them) is unaffected.

## Readers and their reading (additions to the MG-4177 list)

| Reader | Reading |
|---|---|
| `midigenesis analyze` via `openSongForAnalysis` | `program_v1`, or `program_v2` with `--role-reading program_v2` |
| `midigenesis_ws import` via `readLegacy` / `openSong` | `program_v1`, or `program_v2` with `--role-reading program_v2` |
| every other reader in the MG-4177 list | unchanged (`program_v1`; `names_v2` for the studio window) |
| metrics batches, v4 target, chart identity, CHART lock | `program_v1`; the CHART does not switch in place (spec, out of scope) |
