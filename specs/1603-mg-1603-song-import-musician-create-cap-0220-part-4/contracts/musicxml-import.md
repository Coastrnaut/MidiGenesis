# Contract: MusicXML import

Accepted wherever `midigenesis` takes a MIDI file as its song: `.musicxml`, `.xml`, in any letter case. What is not taken over is printed as `score_not_read:` lines on stderr, 20 at most.

| Code | Meaning |
|---|---|
| `musicxml.syntax` | not well-formed, with line |
| `musicxml.encoding` | not UTF-8; a score in UTF-16 is named as that |
| `musicxml.doctype`, `musicxml.entity` | own declarations or an unknown entity |
| `musicxml.too_large`, `musicxml.too_deep` | over a limit: 64 MB, 2,000,000 elements, 10,000 bars, 100,000 quarter notes, 64 levels |
| `musicxml.divisions` | a division of the beat that is no whole number from 1 to 32767 |
| `musicxml.compressed` | an `.mxl` file; save the score as `.musicxml` |
| `musicxml.not_partwise` | another kind of file |
| `musicxml.no_notes` | nothing to import |

Named and left out: a note, rest or step whose length is missing, zero, negative or beyond 256 quarter notes after the start of
its bar, and a note without a readable octave. A step back ends at the start of its bar. A tempo outside 10 to 1000 BPM is named
and kept; one that a MIDI file cannot hold is named and moved to the limit.

Also named: cue notes, metronome marks and dynamics that are not known, bars without a metre, and a time signature of a later
part that differs from the first part's, which holds for the song.

`midigenesis score-check FILE` lists what was not taken over.
