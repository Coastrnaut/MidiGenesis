# RP-403: key accuracy on made-up passages (plan, frozen before the run)

Replaces nothing: E52 stays "not run" (deviations.md item 67). This is a new, later entry.

- **Why no product change is needed.** Protocol 1 in rp-loop-g.md waits for a generator option for 20 seeds. But
  `studio theory key --batch` reads any `.mid` file with its own `acceptable` keys (studio_theory.cpp:350-460, studio_core.cpp:1317,
  143b9de2cf). So the passages can come from a script outside the product. That also makes them independent of the product.
- **Passages.** `rp403-make.py` writes 480: 24 keys x 20 seeds (2026122501 to 2026122520), 8 bars of 4/4, melody, chords, bass, ending V-I.
  Each passage has its own random stream. All 480 differ even after moving them to one key; if one seed's 24 passages were transpositions
  of each other, only about 40 would be different and the binomial test would be wrong.
- **Clusters.** The seed, 20 of them. The validated minimum is 12.
- **Commands** (two, offline): `midigenesis_ws studio theory key --batch --inputs list.json --estimator kk --mode notes_only --json`, then
  `temperley`. `--mode notes_only` must be given: the default is `shipped`, and Protocol 1 left it out. E52's main measure was notes only.
- **Main test, fixed now.** kk, at least 444 of 480 right (one-sided exact binomial against 0.90, p 0.036; 443 gives 0.051).
  Power 0.71 if the true share is 0.93, 0.99 at 0.95. A tie or "undefined" counts as wrong. Report also the interval over the 20 seeds.
- **Independent key check.** In the same script: scale fit, bass at start and end, leading tone, third. It shares no profile, correlation or
  code with the product. On the 480 it names the built key every time. It uses the closing cadence that the script writes, so 480 of 480 shows
  that the labels are right, not that it is a good key finder. Report the agreement between it and the product.
- **Control.** `list-planted-wrong.json`: 24 passages with a label a fifth too high. The product must score near 0 there.
- **Limits.** Clear, made-up passages with one style of writing. It says nothing about real songs, where the estimate named the asked key in
  215 of 419 (RP-452). E52's own classes, lengths and chord-map conflicts are not repeated.

## Frozen on 25 December 2026, before the product was run on the passages

- Build: the published test build `build-proto-c3c9a59fe9` (not gated). Exploratory; E52 stays "not run".
- Script `rp403-make.py`: sha256 fecad19296d48185fa1ae6e49389043d52c63a9cb109adad4ef475b4977b6fd5.
- `list.json`: sha256 0467176c11eec179e832d9967345caf73ca2f8ec71753d9f997bce918991f6a8.
- `list-planted-wrong.json`: sha256 35e7474a68fd675989d61ac3af8280b41cc8deb6901898b69a1b0c0147f35d71.
- The files are kept outside the repository, in `C:/GIT/MidiGenesis-tmp/research-r/RPSET/out/RP-403/`.
- The rule is not changed after the run. If a command refuses an input, the entry is reported as not run, with the reason.

## Result (run on 25 December 2026, 20:45 EST, after the freeze commit f696b4bad6)

**The Krumhansl-Kessler estimate (`kk`) fails the rule: 420 of 480 right (0.875), and 444 were needed.** All three commands ended with
code 0, and no answer was undefined.

| Estimator, notes only | Right | Major | Minor | Interval over the 20 seeds (bootstrap) | Lowest and highest seed |
|---|---:|---:|---:|---|---|
| `kk` (main test) | 420 of 480 | 184 of 240 | 236 of 240 | 0.842 to 0.904 | 0.667, 0.958 |
| `temperley` | 480 of 480 | 240 of 240 | 240 of 240 | 1.000 to 1.000 | 1.000, 1.000 |

- **The errors go one way.** 50 of the 60 wrong answers name the major key a fifth above a major key. Six name the relative
  minor of a major key, three the major key a fifth above a minor key, and one the minor key a fourth above.
- **Agreement with the independent key check:** 420 of 480 for `kk`, 480 of 480 for `temperley` (the check names the built key every time).
- **Control:** 3 of 24 labels a fifth too high were counted as right. The plan expected a score near 0. These three are the error above,
  not a fault of the scoring.
- **What it does not show.** The passages are clear, made up in one style by one script, and end on V-I. A perfect score of `temperley` here
  does not show that it is right on real songs. Only the `kk` rule was fixed before the run; the comparison of the two is exploratory.
- **Why it matters.** The product's check of the key a brief asks for uses `kk` with notes only. A song in the right major key can therefore
  be counted as wrong. How often this changes recorded verdicts is not known yet.
- E52 stays "not run". Scoring script: `rp403-score.py`, beside the files above.

## Follow-up on songs (exploratory, planned and run after the result above, same evening)

`temperley` is no repair. Against the asked key, by the product's rule, songs in major or minor:

| Songs | n | `kk` | `temperley` |
|---|---:|---:|---:|
| Delivered songs | 93 | 71 | 45 |
| Earlier funk songs (RP-452) | 200 | 136 | 94 |

`temperley` names 125 of 127 major songs as asked but only 15 of 166 minor ones; it mostly gives the relative major. The likely reason: its minor
profile expects the raised seventh, which the made-up minor passages here have and our songs hardly do (not tested on its own). So the
default stays. The effect on RP-031 is open, because no page lists its song files with their asked keys. Files: `C:/GIT/MidiGenesis-tmp/research-r/R297/`.
