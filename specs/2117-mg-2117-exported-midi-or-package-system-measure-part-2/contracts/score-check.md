# Contract: `midigenesis score-check FILE [--json]`

For a song (`.mgproj`, `.mid`):

```text
score notes=812 kept=805 f1=0.9914
notation bar 3, part 1 "Lead": 2 notes written as F instead of E#
loss bar 5, part 2 "Pad": C4 at tick 7680 lasts 240 instead of 480 ticks
```

Each kind shows its first five lines in each part, then one line with the number of further ones:

```text
loss part 2 "Pad": 37 more of the kind note_length (--json lists all)
```

`--json` prints one document, `schema` `midigenesis.score_check`, `version` 1, with `notation` and `score` (`notes`, `kept`, `other`, `f1`, `losses`), or `notation` and `not_read` for a score file. `part` counts the parts with notes,
as the score does; a finding without a bar has `bar` null.

For a `.musicxml` file: `notation` lines and `not_read` lines. Exit 0 when the file could be checked, whatever was found; 3 for a file that cannot be read, 4 for one that is no song or score.
