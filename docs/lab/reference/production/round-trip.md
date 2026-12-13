# What survives an export and an import

A MIDI file or a score holds less than a song. This page says what comes back when you import a file that was exported here.

## MIDI

Export, import and export again: the two MIDI files are equal, byte for byte, with three exceptions. A track without notes and
controllers has nothing that an import could keep, so it is missing from the second file. A song without a title gets the name of the
file when it is opened. And when two notes of one key start
together, the export moves one of them by a tick (it says so in its report); note ends of one tick can then stand in another order
in the second file, with the same music. From then on nothing changes.

Not in the file: articulations (a DAW gets them as keyswitches or controllers with `midi-export --articulations`), mute and solo.

Opt-in: `--song-marks` writes the chords and the role of each part as text events. An import reads them back, other programs
ignore them.

```text
midigenesis export song.mgproj --dir out --song-marks
midigenesis midi-export song.mgproj --dir daw --song-marks
midigenesis studio export --input song.mgproj --format mid --song-marks --out out
```

A chord mark that was damaged is left out and named in the import warnings (`import.chord_text_ignored`). When two marks name
different roles for a part, neither counts and the role follows the sound, as without marks. The text of an AI mark stays in the
song's information after an import.

## Score

`midigenesis` reads MusicXML scores (`.musicxml`, `.xml`) wherever it takes a MIDI file. Tied notes become one note. Keys, metres,
tempo, dynamics, chord symbols, staccato, accent, tenuto, marcato and drums are read. Grace notes, repeats, lyrics, slurs and
other signs are not; each is listed. Compressed scores (`.mxl`) are refused: save the score as `.musicxml` first.
A note, rest or step with a wrong length is left out and named, and so is a note without a readable octave. The metre of the first
part holds for the whole song; another metre in a later part is named.

```text
midigenesis score-check song.mgproj
score notes=812 kept=805 f1=0.9914
loss bar 5, part 2 "Pad": C4 at tick 7680 lasts 240 instead of 480 ticks
```

The command writes the score of the song, reads it back and lists the differences: the first five of every kind in every part and
how many more there are. `--json` lists all of them. `kept` counts the notes that come back with the same pitch, start and length.
Notes of one part that start together share one loudness in the score, so a soft hi-hat under a loud snare comes back louder.
`notation` lines are mistakes in the score itself:

| Finding | Meaning |
|---|---|
| spelling | a note of the key is written on the line of another note, such as F for E# in F# major |
| overfull bar | a voice holds more than its bar |
| broken tie | a tie does not reach a note of the same pitch |

## Exporting what you hear

`--exclude-muted` leaves muted tracks out; the export report names them. The export is refused when nothing would be left. Solo is
for listening and never changes an export.

The guided export in the studio looks at the folder again before it writes. When a listed file appeared, went away or was changed
since the list was shown, it writes nothing and shows the new list.

`studio export --export-report` writes `song.mid.export_report.json` (or `song.musicxml.export_report.json`) beside the file. It
lists what the file says differently and names the version of the song it came from. With `--format package` the version is added
to the package's own report.
