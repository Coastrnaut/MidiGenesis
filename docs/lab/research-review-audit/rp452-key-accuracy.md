# RP-452: does the key estimate find the key of our finished songs?

Offline, 0 USD, no model or network call. Exploratory: no registered entry, no claim that one song is better than another, and
nothing was listened to. The part up to "Results" was written before the first result on a real song (2026-12-22, 21:20 EST).
E52 stays not_run. RP-403 (a redesigned entry with labelled passages) is not replaced by this page.

## Question

1. How often does the product's key estimate name the key that the song was asked for, by mode?
2. What does it say when it is wrong, and how much of that comes from knowing only major and minor?
3. Does its own confidence value warn?
4. Do the same songs, moved by 1 to 11 semitones, get the moved answer?
5. Where does the product use the estimate without saying that it is one?

An older page answers a smaller question: rp501-reader-errors.md, 22 of 26 of our plans read right. It had two modal songs.

## Inputs

- Program: `C:/GIT/MidiGenesis-tmp/check-1996e5c352/bin` (source 1996e5c352), `midigenesis.exe` f0e8f64ac7bd71d8,
  `midigenesis_ws.exe` 8a4e9bad073e98ba (first 16 digits; both equal to the drop's SHA256SUMS). All file:line are for that source.
- Songs: every song finished at 21:17 EST in the lanes c, w and g: **423**. 97 are major, 104 minor, 109 dorian, 113 mixolydian.
  **No request names a blues scale**, so that row of the brief stays empty. 154 songs were joined from pieces. 86 were asked to move up
  a whole step in the last refrain ("key lift"). 30 belong to the blind group and are only counted.
- The stated key is the "Scale:" line of the request. In all 423 charts the KEY line has the same tonic and the same seven notes.
- 10 pairs of songs share one request, so I also give the count with one song per request number.
- List of songs with sha256: `songs.json` f7b0c550ee4af34f in `C:/GIT/MidiGenesis-tmp/research-r/runs-42/`.

## The estimate, read from the source

It adds up the sounding time of each of the twelve pitch classes and compares it with a fixed major and a fixed minor profile in twelve
positions (`src/analysis/key_estimate.cpp:83-124`). So it has 24 answers, all major or minor. The bass track counts double.
Its confidence values are the score (the correlation) and the margin (its lead over the second key).

## Rules, fixed before the run

1. Each chart is exported to MIDI. **The key signature and the text "mg:key D dorian" are then taken out**, because the
   export writes the answer into the file. The estimate runs on that file: `studio theory key --mode notes_only --sections`.
2. **Right (main rule): the stated tonic, with minor for minor and dorian, and major for major and mixolydian.** That is the nearest thing
   the estimate can say. Beside it: **strict** (tonic and mode name; a dorian or mixolydian song can never be right) and **tonic only**.
3. A wrong answer gets one class, in this order: *parallel* (right tonic, other mode), *same notes* (the read key has the same seven
   notes as the stated scale: the relative key, or C major and A minor for D dorian), *fifth* (tonic a fifth away, nearest mode), *other*,
   *undecided* (a tie or no key). The number of answers a fifth away is also given for all classes together.
4. Rates have exact 95% Clopper-Pearson intervals; the case is the song. They treat songs as independent. The songs come from few models
   and one set of instructions, so the true uncertainty is larger.
5. Given apart: without joined songs, without and only key-lift songs, one song per request number.
6. **Share explained by only two modes.** Under the strict rule: the wrong songs that are modal and have the right tonic and nearest mode.
   Under the main rule: the error of modal songs beside that of major and minor songs.
7. **Confidence warns** if wrong answers have clearly lower values. Measure: the chance that a right answer has a higher value than a
   wrong one (0.5 is no use, 1 is perfect), with an interval from 1,000 redraws of songs; the error in each quarter of the
   songs sorted by the value; and how many wrong and right answers a line at margin 0.05 would mark. I call it a usable warning only
   if the lower end of the interval is above 0.7.
8. **Moved songs.** All notes outside the drum channel go up 1 to 11 semitones. A track that would pass the highest MIDI
   note goes down an octave as a whole; these are counted. Right is the answer for the unmoved song, moved. The profile method itself
   cannot fail here. One thing in the product can: the file names no bass sound, so the program picks the bass by its register
   (`src/midi/song_open.cpp:93-114`). If a moved bass is no longer picked, its double weight is lost.
9. Also run: the file with its key left in (is the estimate told?), the Temperley profile, bass weight 1, and the baseline "C major".
10. A wrong answer can be the song's fault. For right and wrong answers I give the share of note time in the stated scale and in
    the read key's scale. I do not decide who is right.
11. Everything is made a second time in a new folder. A difference voids the result until it is explained.

**Planted failures (all passed before the plan was committed).** 16 made-up answers must fall into their classes. Eight made-up charts
of known key: the four major and minor ones are read right; a dorian vamp on D and G major chords is read as D major (*parallel*). My own
estimate of the same method gives the product's key on all eight. The check for moved songs must fail when it is given the unmoved answer: it does, 88 of 88.

Scripts (work folder, sha256): `lib42.py` fc885100c565f3e6, `steps42.py` 9daf48e00ef457f3, `analyse42.py` 2f25236128e93ab7,
`snapshot.py` c01b4449fdf84965, `toy42.py` a90d3edbb1181a06, `common10.py` 28d6a4a4aa50801b (from group R10, unchanged).

**Changes from the older protocol** (protocol 1 in rp-loop-g.md: fixtures with 20 seeds and an independent key check): finished songs
instead of generated fixtures, one per request, and the asked key instead of a second reader. So the page measures agreement with the
asked key, not with what a listener hears.

## Amendment 1 (2026-12-22, 22:02 EST, after the first count)

The list was read by hand first (12 songs drawn at random, three per mode); no rule was changed. The first count then showed that my
own estimate differs from the product's in 9 of 419 songs. The plan asks for the reason before any result is used. In all nine, my
script doubled only the bass track that the program names in a warning, or none when there was no warning. The product's answer comes out when every track
with "bass" in its name is doubled. **Changed check:** my estimate doubles every such track, and it must now give the product's key in
all 419 songs and the same score to six digits. This changes only the check of the arithmetic. No reading, class or count depends on it.
Rule 8 of the plan is therefore too narrow: the register rule is not the only way in which a track becomes the bass.

## Results

**In short: on our finished funk songs the estimate names the asked key about half the time (215 of 419). It is right in two of three major
and minor songs, in half of the mixolydian and in one of five dorian songs. Its margin is no usable warning.**

419 of 423 songs were read; the exporter refuses the other 4 (list below). The second run is byte for byte the same: 1,713 files, 0 differ.
All twelve songs read by hand had the class I expected. After amendment 1 my estimate gives the product's key in 419 of 419 songs;
scores and margins differ by at most 0.000002. My lanes are c, w and g only, so the numbering of lanes f200, f300 and f500 is not touched.

### 1. How often it is right

| Asked mode | n | Right, main rule | 95% interval | Tonic only | Same notes | Fifth | Parallel | Other |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| major | 96 | 64 (0.667) | 0.563 to 0.760 | 64 | 18 | 10 | 0 | 4 |
| minor | 104 | 72 (0.692) | 0.594 to 0.779 | 73 | 14 | 2 | 1 | 15 |
| dorian | 108 | 21 (0.194) | 0.125 to 0.282 | 22 | 55 | 0 | 1 | 31 |
| mixolydian | 111 | 58 (0.523) | 0.426 to 0.618 | 58 | 34 | 0 | 0 | 19 |
| **all** | 419 | **215 (0.513)** | 0.464 to 0.562 | 217 | 121 | 12 | 2 | 69 |

- No ties. A tonic a fifth away occurs in 123 songs over all classes, 65 of them dorian. Blues: no song asks for it.
- Without joined songs: 130 of 268 (0.485, 0.424 to 0.547). One song per number: 210 of 409 (0.513). Without a key lift: 178 of 334
  (0.533, 0.478 to 0.587); with one: 37 of 85 (0.435, 0.328 to 0.547).
- "C major" for every song: 11 of 419. Temperley profile: 98 (0.234). Bass counted once instead of twice: 180 (0.430).
- Single sections, songs without a key lift: 1,354 of 3,011 are read in the song's key. A section may truly lean elsewhere, so this is no error rate.

### 2. What it says when it is wrong, and how much the missing modes explain

- Major: the relative minor (18 of 32) or the major key a fifth up (9). Minor: the relative major (14 of 32) or the major key a whole step down (11).
- Dorian: the minor key a fifth up (36 of 87), the major key a fourth up (29) or the major key a whole step down (19).
  D dorian is thus read as A minor, G major or C major. Mixolydian: the major key a fourth up (33 of 53).
- **Strict rule** (the mode name must fit too): 136 of 419 right (0.325, 0.280 to 0.372), 283 wrong. In 79 of the 283 (28%) only the name is missing: tonic and
  nearest mode are right. 140 are modal songs with another answer, 64 are major or minor songs.
- **Main rule:** modal songs are wrong in 140 of 219 (0.639, 0.572 to 0.703), major and minor songs in 64 of 200 (0.320, 0.256 to 0.389).
  Not planned: at the rate of the others, about 70 modal songs would be wrong. The other 70 are about a third of all 204 errors.
- So two modes are a large part of the problem, but not all of it: one major or minor song in three is misread as well.
- The songs keep to their scale: in the wrong ones 99.7% of the note time (median) lies in the asked scale. In 121 of 204 the read key holds just as
  much, in 3 more. The notes often allow both readings; "wrong" means "not the asked key".

### 3. Does its confidence warn? Not well enough

| Songs sorted by margin | Margin | Wrong |
| --- | --- | --- |
| lowest quarter | 0.001 to 0.025 | 68 of 104 (0.654) |
| second | 0.026 to 0.063 | 65 of 105 (0.619) |
| third | 0.064 to 0.117 | 38 of 105 (0.362) |
| highest | 0.117 to 0.313 | 33 of 105 (0.314) |

- The chance that a right answer has the larger margin is 0.673 (0.625 to 0.726); for the score 0.680 (0.627 to 0.728). My line was a lower end above 0.7.
  The values do carry information, but almost a third of the surest quarter is wrong.
- A line at margin 0.05 marks 110 of 204 wrong answers and 62 of 215 right ones.
- Not planned: the product's own marks stay almost silent. "Mode unresolved" would show on 3 wrong and 0 right songs; the "no clear third" line (0.05) also on 3 and 0.

### 4. Moved songs, and is it told?

All eleven moved copies gave the moved answer in **419 of 419** songs (4,609 files; 0.991 to 1.000). No track had to go down an octave. The worry in rule 8 did
not come true. The tracks get their bass role mainly from their names (`src/theory/opened_song.cpp`, `soundOfName`), and names do not move.
With the key left in the file the answer was the same in 419 of 419: the estimate is not told.

### 5. Where the product uses it without saying that it is an estimate

Seen in two equal runs on a made-up D dorian vamp that is read as D major (work folder, `toyrun/mid/toy2.mid`):

- `midigenesis_ws studio adherence --plan P --score F`: "status": "violated", "actual": "D major". The verdict does not say estimate; one general note
  below does. No error rate is given (`adherence_instrument.cpp:421-441`).
- `midigenesis adherence F --prompt "a song in D dorian, 100 bpm"`: the list "asks" says only "not_met". The item below it does say "estimated from the notes".
  **Fault: the note in the same output says that the key item compares the request with the declared key** (`brief_parse.cpp:416-417`). The file declares D
  dorian, D dorian was asked, and the answer is still "not_met". The verdict reads the notes only since MG-2040. I found no open id for the note.

From reading the source only, not run:

- `critique_iteration.cpp:257` and `autonomy_loop.cpp:798`: an edit is refused as "broken" when the key verdict goes from met to not met. A better
  song can be refused because the estimate tips over.
- `autonomy_loop.cpp:242-255`: the check "brief.key" counts as a plain yes or no. `findings.cpp:133-142`: a hard finding, "key from the notes".
- `album_relations.cpp:122-146`, `album_sequence.cpp:48`: pass or fail for the keys of neighbouring songs, and a cost in the song order. The help says "keys from the notes".

Good examples: `theory key --bars` prints "estimate; next G major, 0.062 behind; accuracy not measured", and the studio's key list says "estimated".
Known and pending: a modal request can never be met (MG-2042 AC-2), a relative key is a hard mismatch (MG-2192 AC-1), cards marked "estimated" (MG-3976 AC-2).

### Four charts that the exporter refuses (for Music)

`midigenesis.exe midi-export CHART --dialect funk --out X.mid`, exit 4: song 347 line 252 (PAT hatP HAT: unknown lane), 527 line 226 (PAT padL
SYNPADSWELL: unknown lane), 2002 line 249 (no pattern brRim), 2094 line 127 (a letter that drum grids do not allow; joined song, a repaired copy exists).

## What this means for RP-452 and RP-403

- RP-452: the estimate is not told the key and moves with the notes, but it is **not accurate enough to score key adherence of single songs** of this kind. The
  "as" profile was not looked at and stays refused.
- RP-403 stays open: labelled passages with an independent key check are still missing. E52 stays not_run.
- rp501 found 22 of 26 on plans built by our engines. These are other songs (one style, written note by note by models), so the two rates do not contradict each other.

## Papers: sentences to extend (added 2026-12-22 by the research lead, partly reworded)

- `manuscript.md:1653-1654`. Old: "... it named another key than the plan in 4 (0.154, 95% interval 0.044 to 0.349), each time the relative key or a fifth away".
  Add: "On 419 later funk songs written by models it named another key than the asked one in 204 (0.487, 95% interval 0.438 to 0.536): in 64 of 200 major
  and minor songs and in 140 of 219 modal ones (`research-review-audit/rp452-key-accuracy.md`)."
- `technical-report.md:669` and `:1835`. Old: "22 read as stated" and "22 of 26 of our own plans". Add to each: "and in 215 of 419 later funk songs (0.513, 0.464 to 0.562)".
- `manuscript.md:1281-1282` ("can be an error of the key estimate or of the plan") is supported: the relative major is the commonest error for minor songs here too.

## Repeated by the research lead

At 22:08 EST, with an own MIDI reader and an own calculation of the same method: the same key as the program in 419 of 419 songs, and the
same table (64 of 96, 72 of 104, 21 of 108, 58 of 111; together 215). The KEY line of all 419 charts has the asked tonic and notes. The wrong
note of `adherence` came out again on the made-up dorian vamp.

### Which key it names instead (added 22:16 EST, not planned; asked by engineering)

Written for a song asked in D; "right" follows the main rule. Counted again by the research lead from the raw rows.

| Asked | n | Named key (songs) | Asked key among the first three of 24 | Median distance of the asked key from the first, when it is not first |
| --- | --- | --- | --- | --- |
| D dorian | 108 | A minor 36, G major 29, **D minor 21**, C major 19, F major 2, D major 1 | 54 of 108 | 0.166 |
| D mixolydian | 111 | **D major 58**, G major 33, C major 10, A minor 9, E minor 1 | 92 of 111 | 0.093 |
| D minor | 104 | **D minor 72**, F major 14, C major 11, G major 4, A minor 2, D major 1 | 93 of 104 | 0.064 |
| D major | 96 | **D major 64**, B minor 18, A major 9, E minor 2, F sharp minor 2, G major 1 | 89 of 96 | 0.042 |

- For dorian neither the relative major (C major, 19) nor the same tonic in minor (21) is the commonest answer. It is A minor or G major (65 of 108).
- A minor and C major have exactly the notes of D dorian; G major has one other note. So the scale is mostly found, and the tonic is missed.
- These are no near ties: in half of the dorian songs the asked key is not even among the first three. A better margin rule would not repair that.
- An idea for a later estimate, **not tested**: choose the tonic from something other than note totals (for example the bass note on the first beat, or the last note),
  and only then the mode. Dorian and mixolydian profiles alone need not be enough, because seven modes share the same seven notes.

## Not checked

- What a listener hears as the key, and whether song or estimate is at fault. Whether other styles give the same rates.
- Files without track names, where the bass is picked by register. A reader with four modes.
- The drop's status: it is not gated. Added after the plan (sha256): `hand.py` 8b276b06d04f5a87, `nine.py` 8fcfb6b0b06e8ab2, `own2.py` 05831b3a260c874f, `extra.py` 1b7ed24452e613c4.
