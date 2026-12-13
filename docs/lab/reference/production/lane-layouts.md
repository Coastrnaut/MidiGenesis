# Songs on the lanes of a DAW set

A lane layout is a small file that names the tracks of your DAW set: number, name, and which parts belong there. Every
song exported with the same layout arrives on the same tracks in the same order, so one saved set with its instruments
serves a whole album. Everything here works offline and never changes a song.

```text
midigenesis lanes list
midigenesis lanes copy industrial-26 --out my-set.json --name my-set
midigenesis lanes export song.mid --layout my-set.json --out "song lanes.mid"
midigenesis lanes export song.mid --layout my-set.json --dir exports --name song
```

| Shipped layout | Lanes |
|---|---|
| `industrial-26` | drums on six lanes, metal hits, impacts, three basses, five guitars, synths, pads, choir, strings, piano, drone, risers |
| `general-14` | drums on four lanes, bass, guitar, piano, chords, pad, strings, brass and winds, arpeggio, lead, other |

They name lanes and roles only. Which instrument sits on a lane is your choice, made once in your set.

## Where a part goes

The first rule that fits decides:

Drum parts come before the others, so a kit always gets its lanes. A drum part and another part never share a lane, unless you
assign them to one.

1. `--assign "VOICE LINE=18,3=9"`: the part with this name, or with this number in the song, goes to this lane.
   A name may hold a comma: an entry ends at the comma after its number.
2. **Words.** A phrase of a lane occurs in the part's name ("gtr l" in "GTR L MUTE"). The phrase with the most words wins;
   of two equal ones, the lane that fits the part's sound. "bell" and "bells" are the same word.
   Parts recognised by the same phrase share the lane; a part that another phrase brings to a taken lane goes on to the next rules.
3. **Drums.** The notes of a drum part are divided: kick, snare, hats, cymbals, toms, percussion.
4. **Sound.** A free lane whose words name the family of the part's program: bells, choir, pad, strings, bass, effects.
5. **Role.** The first lane of the part's role (bass, pad, lead, ...) that is still free.
6. Otherwise the part gets its own track after the layout's lanes.

No part is dropped silently. The command prints what needs attention: parts on their own track, notes out of range, and what
is not written. `--verbose` prints every part and every lane, and `--report FILE.json` saves all of it. An existing file is
written over only with `--replace`, and the song and the layout never. For each lane it says what is really on it: a `part`, a `drum split`, a `double` of another
lane (the same notes) or `empty`. Where two parts of one lane play the same key together, the note is written once, as long as the longer
one and in the playing style of the louder one; the report counts whose style stayed. To keep both a muted and an open note,
give the muted ones keys of their own (below).

## What is in the files

- `--out` writes one MIDI file: tempo, metre and markers first, then one named track per lane with music.
- `--dir` writes a folder: the same file, `stems/` with one file per lane, `tempo.mid`, `stems.json` with the report, and the
  import checklist. Every file starts at bar 1 with its silence, so the clips line up.
- The lane files hold no tempo and no metre. Take both from one source: the song file or `tempo.mid`. `tempo.mid` has one very
  quiet note over the whole song to carry the tempo map; mute its track.
- One lane holds one course of each controller. Where two parts of a lane differ, the first part's course is written, and the
  report names what is not written and what now acts on both parts. A bank select and its program belong together.
- Program changes and bank selects are left out, because the sounds live in your set. So are a volume and a pan that a part
  sets once, at its start: they would work against the mixer of your set. Fades stay. `--keep-sounds` keeps all.
- `--keep-empty` also writes the lanes without music. `--exclude-muted` leaves muted parts out.
- MIDI has 16 channels, a DAW set has as many tracks as you like. With more than 15 lanes besides the drums the channels
  repeat, which is harmless where every track has its own instrument. One synthesizer playing the whole file would mix
  lanes; the report says so, and `--keep-sounds` refuses such a file.

A MIDI file holds no track colour; `color` in a layout is for you. No DAW is started or tested by MidiGenesis. Where Ableton
Live takes its tempo from, and whether every tempo change survives the import, is untested: compare the last tempo of the
checklist with your set.

## A whole album

```text
midigenesis lanes album 01.mgproj 02.mgproj 03.mgproj --layout my-set.json --dir out/album --report out/album/lanes.json
```

writes `01 Title.mid`, `02 Title.mid` and so on. Every file has every lane, also the empty ones, so one DAW set with your
instruments fits all songs. Either every song is written or none; existing files are never replaced. An album has at most 999
songs; with more than 99 the names start with three digits, `001 Title.mid`. The file name holds the song's title: after a new title
the next export writes a new file and leaves the old one where it is. Export into an empty folder to see only this album.

A lane has the same MIDI channel in every song: drum lanes channel 10, the others 1 to 9 and 11 to 16 in turn. Drums that you
put on another lane are played on that lane's channel, and the report says so.

A part goes to the lane of its name, then to a free lane that suits its sound. So a part such as "Glow" can find a lane in one
song and have it taken in the next. The command prints one line for each such name, and `--assign` puts it on one lane in
every song:

```text
"Glow": lane 17 in song 01, own track in song 03
midigenesis lanes album ... --assign "Glow=18"
```

`--assign` takes part names here, not part numbers. `--keep-sounds` works for an album only with a layout of at most 15
lanes besides the drums, such as `general-14`, because the empty lanes are written too.

A song workspace with an album can keep the layout: `studio album lanes --set my-set.json` stores a copy,
`studio album export-lanes --out DIR` exports every song with it, and `--clear` removes it. Changing the file later does not
change the album.

## Changing a layout

```text
midigenesis lanes show my-set.json
midigenesis lanes set my-set.json --lane 12 --name "Left guitar" --words "gtr l,guitar left"
midigenesis lanes set my-set.json --lane 27 --name "Voice guide" --words "voice line,vox"
midigenesis lanes remove my-set.json --lane 25
midigenesis lanes check my-set.json
```

## Notes that fit the instrument

Three settings of a lane belong to the instrument you put there. They apply to the exported file only.

```text
midigenesis lanes set my-set.json --lane 1 --map 36=24,35=24
midigenesis lanes set my-set.json --lane 12 --range C1-E5
midigenesis lanes set my-set.json --lane 12 --switches "C0::Palm mute:mute,D0:normal:Open"
```

- `--map` moves keys: the kick on key 36 is written on key 24. The shipped layouts use the General MIDI drum keys; look up
  the keys of your library and fill them in. `40=28:mute` counts only for parts with "mute" in their name, so muted notes can
  go to the keys where your instrument has them. When two keys of a part share one key afterwards, a later note ends the one
  that still sounds; the report counts these.
- `--range` names the keys the instrument can play. Notes outside it are counted in the report and still written. This helps
  with low tunings.
- `--switches` names the keys that change the way of playing, as `KEY:ARTICULATION:NAME:WORD` with either an articulation
  (normal, staccato, legato, accent, tenuto, marcato) or a word of the part's name. The switch is played a 32nd note before
  the first note it stands for, and again when the way of playing changes. Give a switch for both ways of playing: a part
  without one sounds like the note before it, and the report says so. After a short gap the switch waits until the note
  before has started. The report also counts switches that have no time before their note, notes that start together but need
  different switches, and notes of the music that lie on a switch key. Keys below the notes are the best switches.

Keys are numbers or names with middle C = C4. Ableton Live and some instruments call the same key C3.

`set` with a new number adds a lane; `none` empties a value. You can also edit the file by hand; `check` names the lane and
the field of a mistake.
