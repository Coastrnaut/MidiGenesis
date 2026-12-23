# Do the finished songs do what their request asked? Plan

Written 2026-12-22, 20:08 EST, before any count. Results go to `songs-vs-request.md`. Exploratory: no registered entry, no quality verdict,
nothing is listened to, no model or paid call.

## Question

For each field of the request that can be checked: how many songs were asked for it, how many do it, and how is it most often missed?

## Songs

All songs in `f200` whose record says "replied" or "held" and ended by 20:00:00 EST: 456. Text: joined text, else the reply; held songs with their
pieces end to end; 2094 from its repaired copy. MIDI: `midigenesis.exe midi-export FILE --dialect funk --out OUT.mid` from `build-proto-37b6567bed`,
checked against its SHA256SUMS. 265 or so of the files are those of `song-faults-and-likeness.md` (same program, same hash). Six songs make no file.

| set | model and wording | songs |
|---|---|---|
| old | Opus 5.6, old wording (66 of 22 December midday, 6 from trial lanes) | 72 |
| new | Opus 5.6, "write early" wording (151), and the same less one sentence since 19:07 (61) | 212 |
| fable | Fable 5.2, old wording | 63 |
| earlier | Opus 5.5, old wording, 20 to 22 December | 109 |

The sets had different titles at different hours. They are shown side by side and **never ranked**. Songs 922 to 941 count in totals and are never named.

**Seen before this plan:** the request's fixed text; the lists of field values; the results of the two older pages (tempo, metre, length); two songs read in full (1101,
2094), on which the rules were tried. The brief is made by the program: 5 kinds of surprise, 5 kinds of ending, with a lane and a bar count filled in.

## What the request says, and what binds

The request first says "Every field below is binding", then that tempo, metre, swing, groove family, density, front lanes, surprise and ending are binding
and "all the rest is a starting point". So title, scale, form, pocket and hook are asked, not binding. They are counted apart.

## Rules (`rules.py`; bars and lanes read from the MIDI file, form from the text)

Verdicts: **met**, **near** (the idea is there, a number or detail is not), **missed**, **cannot tell**. A beat is a quarter, in 6/8 and 12/8 a dotted quarter.

| field | met | near |
|---|---|---|
| tempo | within 0.5% of the number, quarters | 1.5 times, in 6/8 or 12/8 |
| metre | first metre as asked | - |
| swing | header as asked, and the middle place of the offbeat sixteenths within 1.5 points | header only |
| front lanes | each starts a note in at least half of the bars | each plays |
| scale | 85% of pitched notes in the scale, and no other place of the scale fits better (first 60% of the song if a key lift is asked) | 70% |
| form | sections in the order asked, each kind with at least the bars asked in all | order right, a kind is short |
| bars in all | at least the sum of the form | - |
| length | 2:30 to 3:45 | - |
| change every 4 bars | in sections of 8 bars or more no four bars repeat the four before in lanes, places and pitches | - |
| small place, then rebuild | two bars inside with 3 parts or fewer (kit = one) and fewer than the median, then the median again within 8 bars | - |
| horn fall | a `\` mark in a horn pattern | - |
| *surprise:* lane alone N bars, all return on the one | exactly N bars with only that lane, then 3 lanes or more on the next step 1 | other number, thin return, one other part |
| *surprise:* last refrain up a whole step, no pickup | a section in the last 45% fits the scale two half steps up best; no note of the new key in the beat before | other shift; announced |
| *surprise:* lane plays the hook an octave lower, twice as slow | between 25 and 80% of the song the lane has 4 notes or more of any lane's tune, starts twice as far apart, 12 down | other octave |
| *surprise:* two-beat silence after every phrase of a lane | one section with 2 or more full silences of two beats after that lane, at most one phrase without | fewer, or something rings or ticks on |
| *surprise:* backbeat on one and three for N bars | in N bars (3 in 4 of them) loud snare on one and three, none on two and four | fewer or many more |
| *ending:* stop dead on the one after an N-bar build | last note on step 1, at most two beats, 3 lanes; loudness times number of notes grows by 10% over N bars | no growth, or it rings |
| *ending:* lane plays the hook alone, last note rings | the last 3 notes or more are that lane's, part of a tune heard before, last note two beats | short note, unknown tune |
| *ending:* band fades over N bars, lane keeps the pocket | the others fall to 60% or less, the lane plays in each bar and keeps 70% | others to 75%, or the lane fades too |
| *ending:* held chord on every lane, cut together on the last beat | 75% of the lanes of the last 8 bars hold two beats and end together inside the last beat | fewer lanes, other place |
| *ending:* thins out until one lane is left | the lane is last and alone; the others leave in 3 steps or more | fewer steps |

**Cannot tell by rule:** "slow hook" and "hook alone" for drum lanes (a snare has no octave and does not ring); beats one and three in 6/8 and 7/8. These requests are
counted. **Not tested:** groove family and density (the request gives no measure; part counts are described), pocket and hook (called "only a seed"), quality of the plan.

## Checks

- **Planted cases:** 48 made-up songs, each rule with a case to find and a near case to refuse. All right after one repair (a limit two ticks too strict).
- **Songs not asked for it:** each song is also tested for one surprise and one ending of another kind, drawn at random (seed 31). How often a rule says "met" there is its false alarm rate.
- **By hand:** at least 20 verdicts, drawn at random over all kinds (seed 31), are read in the text before the count is used. If a rule is wrong, it is changed, the change is written down, and
  a new draw is read.
- **Twice:** a second export of the MIDI files and a second count; hashes must agree. Intervals are exact 95%; songs of one lane are not independent.

Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-31/`. sha256 (first 16):
`rules.py` d14ccfb813effffb, `lib31.py` cef0cc6947d67e3c, `export.py` 5ef6b96b9cf38faf, `count.py` bfb8706746365e45, `toytest.py` bae6213fc9d77375, `songs.json` 136e0c8ae036a7b3.
