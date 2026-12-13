# Contract: `midigenesis score-check FILE [--json]`

For a song (`.mgproj`, `.mid`):

```text
score notes=812 kept=805 f1=0.9914
notation bar 3, part 1 "Lead": 2 notes written as F instead of E#
loss bar 5, part 2 "Pad": C4 at tick 7680 lasts 240 instead of 480 ticks
```

For a `.musicxml` file: `notation` lines and `not_read` lines. Exit 0 when the file could be checked, whatever was found.
