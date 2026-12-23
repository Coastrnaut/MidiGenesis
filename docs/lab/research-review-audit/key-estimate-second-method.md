# A better second key estimate (for MG-4244), tried in Python only

Offline, 0 USD. No product program, no build, no network. Exploratory: no registered entry, no quality judgement, nothing was
listened to. The part up to "Results" was written and committed before any method was scored (2026-12-22, 23:00 EST; commit 678eac33f7).
It follows rp452-key-accuracy.md: today's estimate names the asked key in 215 of 419 songs and in 21 of 108 dorian ones.
It mostly finds the scale and misses the tonic. "Right" means the asked key, never "the key a listener hears".

## Question

Which simple method, one that can be explained in a few lines, names tonic and mode (major, minor, dorian, mixolydian) best from the
notes alone? Is it clearly better than today's estimate? "No method is good enough" is a full answer.

## Inputs

- 419 finished funk songs as MIDI without key text (`research-r/runs-42/run1/bare/`, hash of the sorted file hashes 3cdc4670efb52819);
  asked keys from `run1/rows.json`. No song is new to us: how today's method does on each is known. No other method has been scored.
- Other music: 127 songs with a declared KEY in the plan. 99 plans written by models in 18 styles, built by our engines
  (`rp217/songs`), and our 28 own plans at seed 1 (`runs-10/real1/mid`); hash d6dc05caa075d7df. In 116 of them an engine plays the bass from the
  chords of the plan. Almost all are major or minor, so they say little about dorian and mixolydian.

## The methods

H = sounding time of each of the 12 pitch classes, all tracks but drums. B = the same for the bass, which is every track with "bass" in its name.
V(t) = share of the bars **that give a vote** (wording made clear by the research lead) whose bass sits on note t **on beat one**: the lowest bass note that sounds a 64th note after the bar line. A held
note counts, a bar without bass gives no vote. In a file without a bass track the lowest sounding note takes its place.
**Mode rule** for a tonic t: minor if H of the minor third is larger than H of the major third, else major. Then a minor key is dorian if the
major sixth has more time than the minor sixth; a major key is mixolydian if the minor seventh has more time than the major seventh.

| Method | Formula | Weights tried |
| --- | --- | --- |
| today | best correlation of H + B with 24 Krumhansl-Kessler profiles (major, minor) | none |
| M1 bass on beat one | t = largest V(t); then the mode rule | none |
| M2 last bass note | t = last bass note; then the mode rule | none |
| M3 votes and scale | largest V(t) + w x (share of H inside the scale of t and mode) | 1, 2, 4, 8, 16 |
| M4 today with beat one | as today, on H + B + w x (time of the notes that voted); then sixth or seventh as in the mode rule | 1, 2, 4, 8 |
| M5 four profiles | best correlation of H + B with 48 profiles: tonic 5, fifth 4, third 3, other scale notes 2, the rest 1 | none |
| M6 four profiles and votes | M5 + w x V(t) | 0.25, 0.5, 1, 2 |

- The numbers of M5 are the levels of the "basic space" in F. Lerdahl, *Tonal Pitch Space* (2001; source S008 in our register), with the third and the scale notes
  of the mode put in. I know them from the literature and did not open the book here. I found no measured dorian or mixolydian profile in our documents
  with checked values, and I fitted none. The Albrecht-Shanahan values are not verified in our records, so they are left out.
- "today+" (today, then sixth or seventh) is shown to separate the gain of naming four modes from the gain in the tonic. It is no candidate.
- Two tonics with an equal score: undecided, which counts as wrong.

## Rules, fixed before the count

1. **Split** by request number (seed 50, `split.json` e6b3a2b7db9bf8a1). No two numbers share an idea text. Half 1: 214 songs, 205 numbers (major 47, minor 47,
   dorian 54, mixolydian 66). Half 2: 205 songs, 204 numbers (49, 57, 54, 45).
2. **Choice, on half 1 only:** the highest count of "tonic and mode right". If a simpler method is within 2 songs of the best, it is taken instead
   (order of simplicity: M1, M2, M5, M3, M4, M6). For M3, M4 and M6 the best weight; if equal, the smaller one.
3. **Half 2 is opened once**, with everything frozen. All six are shown there with their frozen weight, but only the chosen one can carry the answer.
4. Measures: tonic and mode right; the main rule of rp452 (tonic right, and minor for minor or dorian, major for major or mixolydian); tonic right. Exact 95%
   intervals. Against today: exact McNemar on the same songs, p multiplied by 12 (six methods, two rules).
5. **Clearly better** (worth building beside the old one) if on half 2, under the main rule, the adjusted p is below 0.05, the gain is at least 10
   points, and no mode is more than 10 points below today's. The main rule decides, because today's method can never name dorian or mixolydian.
6. **Good enough to judge a single song** only if, on half 2, the lower end for "tonic and mode" is at least 0.90 and every mode has at least 0.80.
7. **On other music** the chosen method, unchanged, must not be significantly worse than today's (McNemar, p below 0.05) under the main rule. If it is, the page says "for
   our funk songs only".
8. **Warning value**: the lead of the best key over the best key with another tonic (M1: lead in V; M2: V of the named tonic). Usable only if the chance that a right
   answer has the larger value has a lower end above 0.7 (1,000 redraws). On half 1 I also fix a line: the largest of 0.05, 0.10 ... 0.50 that marks at most 20% of the right answers.
9. **Controls** on half 2, chosen method: copies moved by 1 to 11 semitones must give the moved answer; pitches of the bass shuffled among its
   notes; votes at the middle of the bar instead of beat one; no track names; no bass tracks at all; the plain guesses "commonest key of half 1" and "longest bass note".
10. Apart: joined songs, key-lift songs, one song per number. Songs count as independent, but few models and one set of
    instructions wrote them, so the true uncertainty is larger. All steps run twice; a difference voids the result.

## The danger: do our requests put the tonic under the bass?

Counted in all 413 different requests (423 songs); the wording around the idea exists in three versions, and 20 ideas (seed 20) were read by hand.

- **No request says that the bass, a bar or the song starts or ends on the tonic**, root or key note: 0 of 413. The words root, tonic and home stand only in the format
  help ("E2+ root and fifth").
- But **all 413** give a pocket for kick and bass with a loud hit on step 1 of the first bar. The note is left open. All 413 name the
  scale by its tonic and show a format example in A whose bass begins on A. 82 end with a dead stop "on the one", 74 with a held chord.
- The hook they suggest starts on the tonic in 134 and ends on it in 103.
- So the requests make sure that there is a bass note on beat one, and funk habit does the rest. As no request differs in this, the songs themselves cannot show
  how much it helps. Only other music can (rule 7), and there an engine plays chord roots, which may help a bass method as well.

## Checked before the plan was committed

On made-up pieces of four chords in all 12 tonics, M1, M2, M3, M5 and M6 name tonic and mode in 48 of 48 at every weight. M4 names the 24 major and minor ones
and none of the 24 modal ones. Planted failure: a bass on the fifth at every bar line makes M1 wrong 48 of 48 times, and the count shows it. A hand-written file with a
change of metre, a note held over the bar line and drums is read as expected. The scoring stops if my "today" differs from the program's answer on any song.

Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-50/`; sha256: `lib50.py` 07762aeb97577252, `score50.py` 07f94a66a82ade96, `split50.py` 0b2606989b1692f2,
`toy50.py` 0b3b478df8d9cc12, `req50.py` a2ee7ed31684ebd0, `common10.py` 28d6a4a4aa50801b (MIDI reader, unchanged from group R10).

## The choice, from half 1 only (written before half 2 was opened; 23:01 EST)

Tonic and mode right, of 214: today 64, today+ 112, M1 160, M2 136, M3 169 (w = 2; the same for 4, 8, 16), M4 140 (w = 8), M5 139, **M6 178** (w = 1; the same
for 2). Main rule: today 114, M1 162, M2 136, M3 171, M4 142, M5 141, M6 180.

By rule 2 the choice is **M6 with w = 1**: no simpler method comes within 2 songs. Frozen weights for the others: M3 2, M4 8. Line for the warning value: 0.20
(marks 35 of 178 right and 26 of 36 wrong answers on half 1). `choice.json` edbd45a0509d73e2, `choose50.py` d44166e09e32827d. The second run of half 1 is the same byte for byte.

## Results (half 2 opened once, 23:01 EST, after commit 13919d607b)

**In short: on the unopened half the chosen method names tonic and mode in 169 of 205 funk songs, today's in 72. Under the rule that is fair to
today's method it is 172 against 101. But on 127 songs of other styles it is clearly worse: 87 against 110. So it helps with our funk songs only. It is not good enough to
judge a single song, and it must not replace today's estimate.**

| Half 2, 205 songs | Tonic and mode right | Main rule | Won / lost against today, main rule | p x 12 |
| --- | --- | --- | --- | --- |
| today | 72 (0.351, 0.286 to 0.421) | 101 (0.493, 0.422 to 0.563) | | |
| today+ | 99 (0.483, 0.413 to 0.554) | 101 (0.493) | 0 / 0 | |
| M1 bass on beat one | 156 (0.761, 0.697 to 0.818) | 161 (0.785) | 80 / 20 | below 0.001 |
| M2 last bass note | 134 (0.654, 0.584 to 0.719) | 134 (0.654) | 61 / 28 | 0.007 |
| M3 votes and scale | 158 (0.771, 0.707 to 0.826) | 163 (0.795) | 81 / 19 | below 0.001 |
| M4 today with beat one | 116 (0.566, 0.495 to 0.635) | 118 (0.576) | 33 / 16 | 0.25 |
| M5 four profiles | 133 (0.649, 0.579 to 0.714) | 135 (0.659) | 46 / 12 | below 0.001 |
| **M6, chosen** | **169 (0.824, 0.765 to 0.874)** | **172 (0.839, 0.781 to 0.887)** | 81 / 10 | below 0.001 |

### By mode, chosen method beside today's (half 2)

| Asked mode | n | M6 tonic and mode | today, tonic and mode | M6 main rule | today main rule |
| --- | --- | --- | --- | --- | --- |
| major | 49 | 30 (0.612, 0.462 to 0.748) | 32 (0.653, 0.504 to 0.783) | 30 | 32 |
| minor | 57 | 51 (0.895, 0.785 to 0.960) | 40 (0.702, 0.566 to 0.816) | 54 | 40 |
| dorian | 54 | 43 (0.796, 0.665 to 0.894) | 0 (cannot) | 43 | 11 |
| mixolydian | 45 | 45 (1.000, 0.921 to 1.000) | 0 (cannot) | 45 | 18 |

- Rule 5, clearly better on our funk songs: **met** (gain 35 points; the worst mode is major, 4 points lower). Rule 6, good enough for one song: **not met** (lower
  end 0.765; major 0.612, dorian 0.796). Rule 7, other music: **failed**.
- Of the 97 songs that M6 gains in "tonic and mode", 27 come from only naming four modes (today+). The rest is the tonic.
- **Where it fails:** 19 of 36 wrong answers are major songs, read as dorian on the second (7), minor on the sixth (5), or something else (7). Nine are dorian songs read
  as mixolydian a fourth up: a vamp of D minor and G is taken for G. When the tonic is right, the mode is right in 169 of 172.
- Without joined songs 114 of 134 (0.851), joined 55 of 71 (0.775). Without a key lift 136 of 159 (0.855), with one 33 of 46 (0.717, 0.565 to 0.840). One song per number: 169 of 204.

### Does it know when it is unsure?

- On our funk songs yes: 0.848 (0.782 to 0.913), above the line of 0.7. The mark at 0.20 catches 27 of 36 wrong and 40 of 169 right answers; of the unmarked, 129 of 138 are
  right (0.935, 0.880 to 0.970).
- On other music no (not planned): 0.702 (0.610 to 0.793). The mark catches 35 of 41 wrong answers there, but also 43 of 86 right ones.

### Controls (half 2)

Copies moved by 1 to 11 semitones give the moved answer in 2,255 of 2,255; the check fails 2,255 times when it is given the unmoved answer. Tonic and mode right, of
205: as it is 169; bass pitches shuffled among the bass notes 131; votes at the middle of the bar 78; track names unknown 165; bass tracks taken out 84. Plain
guesses: longest bass note 115, commonest key of half 1 6.
So the gain hangs on the bass, and on beat one in particular.

### Other music: 127 songs, method unchanged

| Songs | n | M6, main rule | today, main rule | Won / lost |
| --- | --- | --- | --- | --- |
| all | 127 | 87 (0.685, 0.597 to 0.765) | 110 (0.866, 0.794 to 0.920) | 7 / 30, p = 0.0002 |
| 99 model-written plans, 18 styles | 99 | 63 (0.636) | 86 (0.869) | 6 / 29 |
| our 28 plans | 28 | 24 (0.857) | 24 (0.857) | 1 / 1 |
| major / minor | 68 / 57 | 39 / 46 | 66 / 42 | |

- In the 18 styles M6 has more right than today in 4, as many in 4 and fewer in 10. It loses most in rnb (0 of 6 against 6), jazz (1 of 6 against 6) and chiptune (1 of 6
  against 6). Commonest error: a major song read as mixolydian a fifth up (14 of 41).
- A likely reason (not planned, measured afterwards): the tonic lies under beat one in 44% of the bars of a funk song (median), but in 24% of the bars here. Where
  chords change every bar, the bass votes for every chord in turn.
- Not planned: all six on this set, main rule: M1 39, M2 102, M3 46, M4 113, M5 98, M6 87, today 110. No method is best on both sets.

### How far do our own instructions flatter the bass method?

No request puts the tonic under the bass (0 of 413), but all 413 ask for a loud bass and kick hit on the first beat. I cannot split that share off inside our songs. The size of the
risk shows between the sets: M6 is 35 points better than today's on songs written from these instructions and 18 points worse on songs that were not. **A figure from our funk songs alone
must never be quoted as the accuracy of the method.**

## For engineering (MG-4244)

**The method in ten lines**
1. Take all notes except drums. Add up how long each of the 12 pitch classes sounds; count tracks with "bass" in their name twice.
2. For every bar, look a 64th note after the bar line. The lowest bass note that sounds there gives one vote to its pitch class.
3. Without a bass track, take the lowest note of all tracks at that moment. A bar in which nothing sounds gives no vote.
4. For each of 12 tonics and 4 modes make a profile: tonic 5, fifth 4, the mode's third 3, its other scale notes 2, all others 1.
5. Correlate the totals of step 1 with each of the 48 profiles.
6. Add the share of votes for that tonic (0 to 1): its votes divided by all votes, not by all bars.
7. The key with the highest sum is the answer.
8. Lead = its sum minus the best sum of a key with another tonic. Below 0.20: say "unsure" and name both.
9. Two modes of one tonic with equal sums: name the tonic and say "mode unclear" (2 of 127 other songs, none of 419 funk songs; both tonics were wrong).
10. Report tonic and mode apart, with the version name.

**Advice.** Build it, if at all, beside today's estimate, off by default, for our funk songs. No verdict and no refusal may rest on it. AC-4 of MG-4244 (replace the old one)
is answered: **no**. A lead not planned here and not proven: where both methods name the same tonic it is right in 92 of 106 funk songs and in 80 of 89 others; where they differ, M6 is right in
80 of 99 funk songs and today's in 30 of 38 others. Showing both when they differ would be honest. A rule that picks one of them needs songs that nobody has scored yet:
both halves and the other music are used up now.

**Acceptance test** (generator: `toy50.py` and `fix50.py` in the work folder; all numbers from there)

| Fixture | Wanted |
| --- | --- |
| 4 chord progressions, one per mode, in 12 tonics (major I IV V I; minor i iv VI i; dorian i IV i IV; mixolydian I VII IV I; bass on the root on beat one) | tonic and mode right in 48 of 48; today's names the dorian tonic in 0 of 12 |
| the same with the bass a fifth higher | tonic by votes alone (M1) wrong in 48 of 48: planted failure |
| bare vamp D minor, G major, equal length, held chords | "unsure": G mixolydian, lead 0.156 |
| loop C, G, A minor, F, one bar each | "unsure": C major, lead 0.111 |
| one held C major chord | tonic C, "mode unclear" |
| any fixture moved by 1 to 11 semitones | the moved answer, the same lead |
| a note held over the bar line; a change from 4/4 to 3/4; drums on channel 10 | votes as in `toy50.py`: D, G, A |

## Repeats and checks

- All counts ran twice: text and data files are the same byte for byte (half 1, half 2, controls, other music). My "today" gives the program's key in all 419 songs.
- A second program with its own MIDI reader and arithmetic (`own50.py`) names the same key in 419 of 419 funk songs and 125 of 127 others, and again 169 of 205 on half 2.
  The two differences are the ties of line 9.
- Added after the plan, sha256: `own50.py` f72f48afb734b80d, `extra50.py` 236f3b63f7773ee0, `fix50.py` 3496e24df2ba50e9, `read20.py` a56e0076d6d05695. Outputs: `h2a.txt`
  a6215215c9bead9d, `o1a.txt` 43d27aa907900dc6, `c1a.txt` 4d40486584ca7ecf.

## Repeated by the research lead (23:08 EST)

The method was written again from the ten lines above, with an own MIDI reader and without a look at the helper's code. Half 2: the same (169 and 172 of 205; 81 won, 10 lost; 30, 54, 43 and 45 by
mode). Other music: 87 of 127, 7 won, 30 lost, as above. When the votes are divided by all bars, bars without bass included, half 2 does not change and the other music gives 92 of 127 (6 won, 24 lost):
the verdict stays, but the two readings are not the same method, so step 6 now says which one is meant.

## Not checked

- What a listener hears as the key. Songs by people. Other styles in dorian or mixolydian: only two such songs were there.
- The profile levels against Lerdahl's book. Measured profiles for the modes, if some are published. Single sections, or a change of key inside a song.
- Songs of one brief in the other music resemble each other (often the same style and key), so its intervals and p are too confident.
- Why major funk songs stay at 0.61. Whether sentences in the papers should name this result.

Correction after the plan: the other music has 18 styles, not 17 as first written, and the plan was committed at 23:00, not 23:05. No rule was changed.
