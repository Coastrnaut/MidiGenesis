# Contract: note import (MG-1600)

`midigenesis mgl import FILE [--format abc|json] [--out PLAN.mgl|PLAN.json] [--project SONG.mgproj]`

- Format: `--format`, else the file ending (`.abc`, `.json`); any other ending without `--format` is a usage error (2).
- Without `--out` the plan is printed. Messages go to standard error. Exit codes are those of `mgl compile`.
- A refused import writes none of the files.

## JSON list

`schema` = `mg.theory.notes/1`, `ppq`, `meter` `[n, d]`, `voices[]` with `name` and `notes[]` of `tick`, `dur`, `pitch`.
Optional: `title` (else `passage_id`), `tempo` (beats per minute, default 120), `key` `{tonic_pc, mode}`;
per voice `role`, `program`, `channel` (1..16); per note `velocity` (default 90).
`chords` and `phrase_ends` are left out with a note. Other fields of the published list describe it and are ignored.

## ABC

| Read | Rule |
|---|---|
| Header | `X T M L Q K V`; other fields are left out with a count |
| Metre | `n/d`, `C`, `C\|`; default unit length 1/16 below 3/4, else 1/8 |
| Tempo | `1/4=120`, or `120` for that many unit lengths per minute, with optional quoted text |
| Key | tonic with major, minor or a church mode; `K:none` is C major without signature |
| Notes | accidentals last to the bar line, for that letter and octave; `C` is middle C (MIDI 60) |
| Lengths | `n`, `/`, `/n`, `n/m`, `>` `<` (up to three), tuplets `(p`, `(p:q`, `(p:q:r` with p 2..9 |
| Rests | `z`, `x`, `Z`n whole bars |
| Chords, ties | `[CEG]`, `-` |
| Repeats | `\|:` `:\|` `::` and endings `1` and `2` |
| Voices | `V:` lines and `[V:]`; each is one track |
| In the tune | `K:` and `L:` may change |

Left out with a count: lyrics, words, decorations, grace notes, slurs, chord names, comments' formatting lines (`%%`).
Refused: a second tune, `&` overlays, a metre or tempo change inside the tune, `M:none`, key signatures with listed
accidentals, octave or transpose settings, endings above 2, a bar that does not fill its metre. Short bars are allowed
only at the start, at the end of the tune and at a repeat or double bar.

Defaults: tempo 120 quarter notes per minute, velocity 90, no role, program or channel stated (the compiler assigns them
as for any track without them). The plan has one section `ALL`; a short first bar becomes the plan's `PICKUP`.

## Limits

Input is at most 1 MiB, the limit of an MGL document. Above any limit the import is refused, in the ABC reader with
`mgl.import.abc`, in the list reader with `mgl.import.notes`.

| Limit | Value | Counted |
|---|---|---|
| Voices | 64 | every `V:` name, or every entry of `voices` |
| Notes as written (ABC) | 100,000 | each note of a chord, each rest and each bar line, all voices together |
| Notes as played (ABC) | 100,000 | each note of a chord and each rest after repeats are written out, all voices together |
| Notes in one chord (ABC) | 128 | |
| Length of a note, rest or voice (ABC) | 1,000,000 whole notes | |
| Whole numbers (list) | -2147483648 to 2147483647 | `ppq`, `tick`, `dur`, `pitch` and the optional numbers |

A note list of 1 MiB cannot hold 100,000 notes, so that limit needs no check of its own there.

## Codes

| Code | Meaning |
|---|---|
| `mgl.import.abc` | the ABC text cannot be read; line and column |
| `mgl.import.notes` | the JSON text is not a readable note list; the message names the JSON path |
| `mgl.import.left_out` | note: content without a place in the plan, with count and first line |

Every other refusal carries the plan's own code (for example `mgl.schema.pitch`, `mgl.sem.range`, `mgl.schema.duration`,
`mgl.patch.overlap`) and starts with the place in the input.
