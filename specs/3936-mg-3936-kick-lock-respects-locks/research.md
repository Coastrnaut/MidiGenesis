# Research: MG-3936

## D1: the check stands in the command, not in the generator

- **Decision**: `cmdKickLock` copies the song after reading it and calls `refuseLocked(before, comp)` after `lockBassToKick`, before the
  output is built.
- **Rationale**: the same place as in every other command (MG-3558). The function compares the whole song, so it also sees a free
  note that moves into locked bars. The generator is also used on tracks without a song around them.
- **Alternatives considered**: skip locked notes in `lockBassToKick` (a half-done lock, see the clarification); a check by track only
  (misses sections and regions).

## D2: what needs no code

A run that moves nothing leaves the song equal to the copy, so nothing is refused. The drum track is not changed. A chart has no
locks. For outputs `.mid` and `.mgchart` the check comes before the conversion.

## D3: the guard reads the sources

- **Decision**: a part of `locks_before_saving_check` reads the `.cpp` files of `src/cli` (with `studio`), finds each function that calls
  `saveAny(`, `saveProject(` or `compositionToSmf(`, and compares them with `tests/cli/song_writers.tsv`. A function that is listed as
  `checked` must call `refuseLocked(` before its first such call (MG-3937 gives shape, harmonize and restyle that same function).
- **Rationale**: a new command is noticed without anybody remembering the list. Three names are enough today: every song that the
  command line writes passes one of them. The search is plain text: a function begins at a line that starts in the first column and
  has a bracket; its name is the word before the bracket.
- **Limits**: a command that writes a song through a new function of the core is not seen until its name is added; a check that is
  called under a condition counts as a check. The cases with real songs cover the commands themselves.
- **Alternatives considered**: running every command of `--help` on a locked song (most need their own inputs, and a new one would
  still be missing); a list only in the documentation (that is what failed).

## D4: the commands of the studio core

They store through the song workspace, which checks every version itself. Their functions that build a MIDI file export or measure a
song; they are in the list with that reason.
