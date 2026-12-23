# Technical faults and likeness in the finished songs of 22 December: plan

Written 2026-12-22, 18:46 EST, before any fault or likeness was counted. Results are on `song-faults-and-likeness.md`.
Exploratory: no registered entry, no claim that one song is better than another, no CHART score, no ranking by quality. Nothing
is listened to. No model, network or paid call.

## Question

1. Do the finished songs have technical faults that a player would meet?
2. Are some of them too alike: do two songs share bass, melody or drum passages more than chance gives?

## Songs

The 271 finished songs of groups c, w and g (66, 151, 54; see `write-early-wording.md`), ended by 17:55 EST. The text is `joined.txt` if there is
one, else `reply.txt`. Song `w2094-funk:001` is read from the repaired copy (one line break added). The 15 held songs are read with their pieces put
end to end. A song is named by its number: lane number + cell - 1 (`w2094-funk:003` is 2096). Checked: 1,844 planned numbers, each with one title.
Songs 922 to 941 (30 songs) are a closed listening pair. They count in totals. No list, example or pair names one.

MIDI files are made from copies with `midigenesis.exe midi-export FILE --dialect funk --out OUT.mid`, from `build-proto-37b6567bed`, all 53 files in
`bin/` checked against its SHA256SUMS. The songs' own folders are only read.

**Seen before this plan.** From the older page: every song lasts 2:30 to 3:45 and has the metre of its brief; about 21 of 255 header tempi differ from the
brief; 1 of 141 w songs makes no file without the repair. One song's list of tracks (2012: note range and channel of each lane) was printed to learn the file's
shape. It showed that lanes share channels and that no program change is written. The writer's code (`src/mgl/chart_smf.cpp`) was read: it ends each note
4 ticks before the next of the same pitch in the same lane and leaves out notes under 5 ticks. So rules 1 to 3 below should find nothing; they are run all the same.

## Part 1: rules

"Surely" = the file contradicts its own text, its brief, or what the instrument can play. "Perhaps" = it can be meant. Bars count from 1.

| rule | surely a fault | perhaps meant |
|---|---|---|
| 1 stuck note | a note that never ends | a note longer than 8 bars |
| 2 zero length | length 0 | under 10 ms, drums left out |
| 3 same pitch twice | a note starts while the same pitch sounds, same lane and channel | - |
| 4 range | outside this page's reach table | inside it, but outside the range the request states |
| 5 drums | a drum lane off channel 10, or a pitched lane on it | a drum key outside 35 to 81 |
| 6 never plays | a lane has written patterns or a derived line, and no note | a pattern never used; a sound named and nothing written |
| 7 silence | at least one whole bar, or 2 s, with nothing sounding, and no `mute ALL` there | the same, with `mute ALL`; a bar or more before the first note |
| 8 ending | no END OF SONG; or the brief lets the last note ring and it lasts under one quarter note | nothing sounds in the last bar |
| 9 length | outside 2:30 to 3:45 | - |
| 10 tempo, metre, swing | differs from the brief (tempo by over 0.5%) | tempo ratio 2, 1/2, 3/2, 2/3, 3 or 1/3: the same beat in another unit |
| 11 left bent | a whole note is held at a fixed bend of 0.1 half step or more (bend range 2) | - |
| 12 turned down | - | a whole note under CC7 or CC11 below 20 |

- **Whose range table.** "Stated" is the lane table in the song request: BASS B0-G3, TPT E3-C6, SAX Db3-A5, BONE E2-D5, SOLO Ab2-E5, VOX E2-A5. The request gives no
  range for the other lanes. "Reach" is this page's own table, from common knowledge of the instruments, not from a source: BASS B0-G4, guitars E2-E6, CLAV F1-E6,
  EP E1-E7, ORGAN C2-C7, PIANO A0-C8, TPT E3-F6, SAX Db3-Gb6, BONE Bb1-F5, SOLO Ab2-C6, STRINGS E1-E7, VOX C2-C6, VIBES F3-F6. Synths and FX have none. A sampled
  instrument can be narrower.
- **Counted, not called a fault:** notes the writer cut short because the same lane struck the pitch again (gap of exactly 4 ticks); lanes that share a channel, with
  notes that would clash or be bent by the other lane if one synth played the whole file. With one instrument per track this does not matter. Also the program's own
  remarks at export.
- A "cut" last bar in the sense of a pattern longer than its last place is not tested; only the four signs in rules 8 and 1.
- All "surely" cases that are few (20 or less for a rule) are looked at one by one in the text. If the rule itself is wrong there, the page says so; the count stays.

## Part 2: rules

- **Line.** One note per sixteenth step: the lowest for bass (BASS, SYNB), the highest for the other lanes. Melody = GTS, EP, ORGAN, PIANO, TPT, SAX, BONE, SOLO, STRINGS, LEAD, VOX,
  TALK, VIBES. Left out: scratch guitar, chop guitar, clavinet, brass pad, pickup (they comp or colour). A passage may match in another lane of the same kind.
- **Passage = 8 notes in a row**, compared by the steps between pitches and between onsets. So a transposed or moved copy still matches. At
  least 3 different pitches, no gap over 16 steps. Why 8: a funk bass bar has about 6 to 9 notes, so 8 is about one bar, half of the usual two-bar pocket. Four or five notes
  are common property. Lengths 6 and 12, and 8 notes by pitch steps alone, are shown beside it to see how much the choice matters.
- **Drums, apart:** two bars in a row with the same kick and snare places (snare hits of loudness 60 or more), at least 6 hits. Common funk bars will match by nature.
- **Likeness of a pair** = number of different passages both songs have. A two-bar figure of 16 notes shared in full gives about 9 to 16. Repeats do not add.
- **Baseline.** Every song is shuffled inside itself: the rhythm stays, the pitches of each bar change places; for drums the beats of each bar change places. Equal bars are
  shuffled alike, so a song keeps its amount of repetition. 20 shuffles of all songs. This baseline is weak: songs of one genre share habits that a shuffle destroys. Beating it means "not by chance", not "copied".
- **Marked pair:** more shared bass passages, or more shared melody passages, than the highest pair in any of the 20 shuffles.
- **The ten most alike pairs:** by shared bass + melody passages, open songs only, with the bars of the longest shared run, and what the two briefs have in common (pocket, hook, family).
- **Neighbours:** within each group, the share of pairs with any shared bass or melody passage, for numbers at most 5 apart against the rest. Test: song numbers are dealt out anew 2,000 times;
  how often is the near share as high? Same lane and pairs across groups are listed. A closed pair has one brief in two groups, so equal numbers are left out here.
- **The example in the request** ("don't use its music") is compared with every song in the same way.
- Likeness is no copyright verdict and says nothing about quality.

## Checks and repeat

Every rule has a planted case on made-up songs (`toytest.py`): 13 rules with a case that must be found and, for most, a near case that must not; a bass figure moved 17 bars and up five half
steps; a horn line moved half a bar into another lane; and a check that shuffling breaks both. All 40 were right after three repairs made before this plan (a program path, one planted case that was
wrong, bar numbers for notes the writer moves a few ticks ahead of the bar line). Everything is run twice into new folders and compared by hash. An extra look is labelled "not planned".

Work folder: `C:/GIT/MidiGenesis-tmp/research-r/runs-22/`. sha256:

- `lib.py` `cdc7f699e6d38fc5f85993e32e6953662e610b59800b9a2941a1c0bc12d58957`
- `export.py` `848431e44098fd8d7e111703806eec29c461ec50871d4eaab654b39aacd36ad5`
- `faults.py` `25b1b7fc983dbb0ae16c6d00e80c809a05502ad9f1f9b68f54dedcc6f953f5e9`
- `like.py` `45ac15dbd395bbf223ac39f3d66cdadde9df366659b08c8a952936edaf51da55`
- `notes.py` `1afd0d719bdbccc1022ea7f1f4ff7acaac54115b7ea36e52219ef6289a8bf793`
- `toytest.py` `c30829a9a1a27ea25dace440cb8a4e9eb89fb15823270bafad1b0b65e790fbc9`
- `example.mgchart` `fe2bbe628d8c12ffa4dbf0accd1979efc983ccbaacba6e2d39a4790c435cf013`
- `../seam/2094-fixed.mgchart` `7a5f9e57eee4cf25878f70c7733fa59f4f3bf77120fcc2fc4eab7bf78881367e`
- `../runs-21/run1/cells.json` `84a610cd57211023bf3b6c3f7dde9c4e1303bb6edfbafeeb08651150621bc91e`
- `bin/midigenesis.exe` `728a4267b6fa8a004d562ab7742201e90dfa39c94533335e8a7a34da087f81b6`
