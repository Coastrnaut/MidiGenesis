# Research: Theme and hook recurrence read from the notes

## Which intervals a theme has

- Decision: a recorded theme is stored in scale steps. Its semitone intervals are built from every step of the song's scale as a start (seven patterns in a seven-note scale). A place matches when its semitone intervals equal one of these patterns, or when its scale steps in the song's key or in the key of its section equal the theme's steps.
- Rationale: a return moved by a fourth keeps its semitones but not its steps in the old key (C major 60 64 62 67 65 moved by 5 ends on B flat); a sequence keeps the steps but not the semitones. Both are heard as the theme.
- Alternatives considered: steps only (the MG-1270 rule) misses the fourth; semitones of the first tagged place only needs a tag.

## Rhythm of a recorded theme

- Decision: the distance between two starts must equal the recorded note length at one speed for the whole place (as recorded, half or double), within a sixteenth of a quarter note. A longer distance is accepted when the note before stops in time, because the record of a theme leaves out its rests. A recorded length of 0 means "not known" and is not compared.
- Alternatives considered: no rhythm comparison (MG-1270) finds chance matches in untagged notes.

## Unnamed figures

- Decision: per part, five to sixteen notes in a row, at least two different intervals, same semitone intervals and same distances between starts (rounded to a sixteenth of a quarter note), two places without overlap; the longest figure first, and notes already counted are not counted again.
- Rationale: five notes with two different intervals are rarely equal by chance; the control test shows a melody without a repeat.
- Alternatives considered: the literal search of `studio melody motifs` (MG-1648) needs equal pitches, so a moved return is missed; its report is unchanged.

## Where the mark is stored

- Decision: metadata entry `hook.mark` = `<track id>:<first bar>:<end bar>` (bars from 0, end not included).
- Rationale: metadata travels with the song file, versions and archives; note tags would change notes and the metric that reads them.

## Existing hook metrics

- Decision: `song.hook_recurrence` and `song.hook_distinctiveness` keep their rule. The report has `return_match` and `distinctiveness` of the declared hook instead.
- Rationale: decision 325 (CHART-read metrics must not change).
