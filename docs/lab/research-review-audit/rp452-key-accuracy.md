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

## Amendment 1 (2026-12-22, 22:05 EST, after the first count)

The list was read by hand first (12 songs drawn at random, three per mode); no rule was changed. The first count then showed that my
own estimate differs from the product's in 9 of 419 songs. The plan asks for the reason before any result is used. In all nine, my
script doubled only the bass track that the program names in a warning, or none when there was no warning. The product's answer comes out when every track
with "bass" in its name is doubled. **Changed check:** my estimate doubles every such track, and it must now give the product's key in
all 419 songs and the same score to six digits. This changes only the check of the arithmetic. No reading, class or count depends on it.
Rule 8 of the plan is therefore too narrow: the register rule is not the only way in which a track becomes the bass.
