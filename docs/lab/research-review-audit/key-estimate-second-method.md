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
- Other music: 127 songs with a declared KEY in the plan. 99 plans written by models in 17 styles, built by our engines
  (`rp217/songs`), and our 28 own plans at seed 1 (`runs-10/real1/mid`); hash d6dc05caa075d7df. In 116 of them an engine plays the bass from the
  chords of the plan. Almost all are major or minor, so they say little about dorian and mixolydian.

## The methods

H = sounding time of each of the 12 pitch classes, all tracks but drums. B = the same for the bass, which is every track with "bass" in its name.
V(t) = share of bars whose bass sits on note t **on beat one**: the lowest bass note that sounds a 64th note after the bar line. A held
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

| Half 1, 214 songs | Tonic and mode right | Main rule |
| --- | --- | --- |
| today | 64 (0.299) | 114 (0.533) |
| today+ | 112 (0.523) | 114 (0.533) |
| M1 | 160 (0.748) | 162 |
| M2 | 136 (0.636) | 136 |
| M3, w = 2 (same for 4, 8, 16) | 169 (0.790) | 171 |
| M4, w = 8 | 140 (0.654) | 142 |
| M5 | 139 (0.650) | 141 |
| **M6, w = 1** (same for 2) | **178 (0.832)** | 180 |

By rule 2 the choice is **M6 with w = 1**: no simpler method comes within 2 songs. Frozen weights for the others: M3 2, M4 8. Line for the warning value: 0.20
(marks 35 of 178 right and 26 of 36 wrong answers on half 1). `choice.json` edbd45a0509d73e2, `choose50.py` d44166e09e32827d. The second run of half 1 is the same byte for byte.
