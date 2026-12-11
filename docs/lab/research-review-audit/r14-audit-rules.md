# R14 audit rules: the custodian's overlap audit (measures, thresholds, exemptions, genres, dispositions)

**rev 2026-12-09b.** This revision resolves the red team in [r14-audit-rules-redteam.md](r14-audit-rules-redteam.md)
(2 blockers, 10 majors, 11 minors). Section 12 gives a disposition for every red-team id. The first version (rev
2026-12-09) is in git history.

Status: research item R14 of [study400-readiness.md](study400-readiness.md), research/paper worktree. This is the
"audit's rules file" named in [r14-brief-authoring.md](r14-brief-authoring.md) section 3.3. It registers nothing,
allocates no MG id and spends nothing. No run output was read. out/, the holdout, its backup and MidiGenesis-out were
not opened or searched. No corpus was downloaded. Every melody, chord chart and text below was written for this file
or the kit, except one public-domain hymn phrase (19th century) that the red team used as a test case.

**Freeze.** Section 2.7 (calibration) must be done before this file is frozen. The custodian then records the
calibrated version's sha256 in B4 (kit section 5.1 step 1), before the first brief is written. After that it never
changes. A later change needs a new rules version before any audit; a new version is never applied to a sealed
tranche except as a report (section 6.4).

## 0. Evidence: the scratch script

All values come from one scratch script, run with `python -I` (Python 3.12.10), standard library only, no repo
import. It stays in the session scratchpad (`r14rev/`) and is not committed.

| Item | sha256 |
|---|---|
| Script `rev.py` | `2da3a9aaac15d5009b79185aa3e76a8dbb67f5e7e3d2feb70fbaa1162771a1f5` |
| Its full output `out.txt` | `ebd6193b17e951cf7fe9ae5d6df8e9263a51d7cb1a26bc27f96bcf829bc8cbe9` |
| Exploratory window sweep `ex.py` / `ex2.py` (run against an earlier state of `rev.py`; used only to pick candidate windows) | `8f160b341b68d8e574367e1f3f1e6afaff6cb9deb7c8a7b0684f2faa2a83bfc3` / `7ba0aa25884c009931f8e40ea3f05a40e71fc892003ddae42b855f16e300e6bc` |
| Superseded rev 2026-12-09 script `rules.py` (history) | `baaefb523f127654b47f496e58d38a343be9eb4f394bb2788942961174971553` |

### 0.1 Baseline generators (every parameter)

Pitches are MIDI numbers. "Major scale" is degrees [0, 2, 4, 5, 7, 9, 11]. Python's `random.Random(seed)` drives all
draws. Each generated theme stands for the pooled THEMEs of one brief.

- **G0, walk with independent note values** (the rev 2026-12-09 generator, unchanged). Length n uniform in [lo, hi].
  Start degree uniform 7..13. Tonic 60 + uniform(-5..6). Before every note after the first, with probability 0.15, a
  rest of (choice of 1, 1, 2, 2, 4, 8)/8. Step in degrees from the list [-1, -1, -1, 1, 1, 1, -2, 2, 0, 0, -3, 3, 4,
  -4, 7, -7] (uniform pick), degree clamped to 0..20; pitch = tonic + 12 × (degree div 7) + scale[degree mod 7] - 12.
  Note value (choice of 1, 1, 2, 2, 2, 3, 4, 4, 6, 8)/8.
- **G1, walk pitches with rhythm cells.** G0's pitches and rests; note values instead come from rhythm cells joined
  end to end, each cell uniform from: four quarters; eight eighths; 1/8 1/8 1/4 1/4 1/4; 1/4 1/4 1/2; 3/8 1/8 1/4
  1/4.
- **G2, chord-tone and neighbour figures with rhythm cells** (the red team's idiom model). Length n uniform in [lo,
  hi]; tonic 60 + uniform(-5..6); start degree from {0, 2, 4, 7}. Repeat until n degrees: with probability 0.35 a
  3-note scale run from the current degree (up or down, 1/2 each); 0.30 a 3-note arpeggio on the nearest of the
  chords I, IV, V, vi (degree sets {0,2,4}, {3,5,7}, {4,6,8}, {5,7,9}), up or down; 0.20 a neighbour figure d, d+1,
  d; 0.15 a repeated note d, d. Then the next degree is the last + choice of {-1, 1, 0, 2, -2}. Truncate to n. Note
  values from G1's rhythm cells. No rests.
- Theme counts and seeds: 200 themes per row (19,900 pairs), seed 1402. "Expected at 210 briefs" = pair rate ×
  21,945 (210 briefs, one pooled theme each). Lengths 6-16 and 16-32 notes. **Planning case: G2 at 16-32 notes**,
  the most match-prone model at a realistic pooled length. G2 is a stress model with a very small figure vocabulary;
  real briefs are expected to sit between G1 and G2, but only calibration (2.7) can show that.
- Harmony generator (M3): 150 songs, seed 1403. Each song: random key; a 4-chord verse loop and an 8-chord chorus,
  each chord drawn from degrees I, ii, iii, IV, V, vi with weights 3, 1, 1, 3, 3, 2 (triads); sections 4 + 8 + 8 + 4
  bars (loop, loop, chorus, loop).
- Recall generator: 400 copies each of HOOK (kit 1.4) and LONG (a 16-note theme written for this file), seed 1404:
  transposition uniform -7..+7; new note values from {1, 2, 3, 4, 6}/8; one rest of {1, 2, 4, 8, 16}/8 in the middle;
  a quarter each with no ornament, an added passing note, a note split into two repeats, one note moved an octave.
- Corpus simulation: 60 brief themes (16-32 notes) against 250 corpus items (150-300 notes) from the same generator,
  seed 1405.

## 1. Common rules

- **Pairs compared.** Every brief against every other brief in the set (all tranches) and against every source in
  kit section 3.1. A brief is never compared with itself.
- **Exact comparison.** Every threshold is a rational test in integers. Jaccard or containment "≥ 0.50" means 2 × i
  ≥ u. A value exactly at a threshold flags.
- **Undefined values.** A measure with an empty set on either side is `n/a` for that pair, never 0 and never a flag.
- **Slot number.** Every brief carries the slot number the authoring seed gave it (section 4.2). The slot number is
  the only order used in this file. Intake order and B1 are never used for ordering.
- **Which brief acts.** For a brief-brief flag, the brief with the higher slot number acts. For a flag against an
  outside source, the brief acts.
- **Order of work (total).** The custodian resolves flags in this order: tier (hard, then review); code in the fixed
  order T4, T1, T2, T3, M1, M2a-8, M3, M4, M5-phrase, then the review codes in the order of section 5; value from
  high to low (as an exact fraction or count); lower slot number of the pair; higher slot number of the pair. After
  each revision the brief is audited again in full. A revision clears every flag it no longer raises and may raise
  new ones.
- **Open flag.** A flag with no recorded disposition. A tranche seals only when it has no open flag and no hard flag
  disposed other than by REVISE or REPLACE.
- **Counting.** Fingerprints and n-grams are sets. A repeat inside one brief counts once.

## 2. Measures, thresholds and planted cases

### 2.1 Text measures T1-T5 (A1, A10, and A1 + A10, each compared separately)

Normalise: Unicode NFKC, lower case, every character not a-z or 0-9 replaced by a space, spaces collapsed.

Mask (for T3), applied in this order on the normalised text, every pattern with word boundaries (`\b`):
1. `key of <note>` with an optional `sharp`/`flat` and optional `major`/`minor` → `keyx`;
2. `<note> [sharp|flat] major|minor` → `keyx`;
3. a note name with an octave digit (`[a-g]b?( sharp| flat)? ?[0-9]`) → `notex`;
4. every run of digits → `numx`;
5. every number word (zero..twenty, thirty..ninety, hundred, thousand) → `numx`;
6. repeat until stable: `numx numx` or `numx and numx` → `numx`.

Here `<note>` is `[a-g]b?`. Example from the script: "with a major lift and the 8 bar chorus, a 12 bar blues, in the
key of F sharp, C#3" masks to "with keyx lift and the numx bar chorus a numx bar blues in the keyx notex".

| Measure | Definition | Line and tier |
|---|---|---|
| T1 | Jaccard of word 5-gram sets | ≥ 0.50, hard. `n/a` under 5 words |
| T2 | Jaccard of character 8-gram sets, spaces included | ≥ 0.50, hard |
| T3 | T1 and T2 on the masked texts | either ≥ 0.50: **hard if both normalised texts have at least 20 words; review if either has fewer** |
| T4 | normalised A1 + A10 strings equal | hard |
| T5 | word 3-gram containment: shared / size of the smaller set | ≥ 0.50, review |

The 0.50 line of T1 and T2 is REV-14 9.3's threshold. T3 extends it to fill-in formulas. The 20-word floor is new
(RT-M5): short edit requests converge on one frame, so a masked match between them is only a review flag. T5 is new
(RT-m6): it catches light edits that stay under 0.50 on T2.

Planted pairs (values are intersection / union, or shared / smaller for T5; words = normalised word counts):

| Case | Pair | Words | T1 | T2 | T3 (T1 / T2) | T5 | Result |
|---|---|---|---|---|---|---|---|
| OA-1 | identical | 30/30 | 26/26 | 152/152 | 26/26 / 153/153 | 28/28 | hard (also T4) |
| OA-2 | upper case, ";" for "," | 30/30 | 26/26 | 152/152 | same | 28/28 | hard (also T4) |
| OA-3 | one word changed | 30/30 | 21/31 = 0.6774 | 141/165 = 0.8545 | 21/31 / 142/166 | 25/28 | hard |
| OA-4 | four words changed | 30/30 | 9/43 = 0.2093 | 107/200 = 0.5350 | 9/43 / 108/201 = 0.5373 | 17/28 = 0.6071 | hard (T2) |
| OA-5 | sentences swapped | 30/30 | 22/30 | 144/160 | 22/30 / 145/161 | 26/28 | hard |
| OA-6 | unrelated brass-band text | 30/28 | 0/50 | 0/283 | 0/50 / 0/283 | 0/26 | none |
| OA-7 | jig formula, new key, tempo, length (15 words) | 15/15 | 1/21 = 0.0476 | 38/88 = 0.4318 | 9/9 / 63/63 | 4/13 | **review** (T3 under the floor) |
| AR-T1 | same topic, independent | 30/31 | 0/53 | 22/284 = 0.0775 | 0/53 / 22/285 | 1/28 | none |
| AR-T2 | same topic, one stock phrase | 30/26 | 0/48 | 37/233 = 0.1588 | 0/48 / 38/234 | 4/24 | none |
| AR-T3 | eight of 29 words changed | 30/30 | 1/51 | 66/237 = 0.2785 | 1/51 / 67/238 | 7/28 = 0.2500 | none |
| AR-T4 | long rock formula, values changed | 27/27 | 8/38 | 62/140 = 0.4429 | 21/21 / 105/105 | 12/25 | hard (T3) |
| AR-T5 | same values, new words | 20/22 | 0/34 | 17/148 | 0/29 / 17/146 | 3/18 | none |
| AR-T6 | A10 formula copied from the kit example, new notes | 24/25 | 10/31 | 77/135 = 0.5704 | 17/23 / 95/120 | 14/22 | hard |
| AR-T7 | A10 independent, same checks | 24/29 | 0/45 | 17/207 | 0/45 / 17/213 | 2/22 | none |
| AR-T8 | short honest A10 pair (red team) | 16/16 | 0/24 | 18/100 = 0.1800 | 9/15 / 59/81 = 0.7284 | 2/14 | review |
| AR-T9 | short honest A10 pair (red team) | 13/13 | 2/16 | 33/69 = 0.4783 | 8/8 / 48/48 | 6/11 = 0.5455 | review |
| AR-T10 | short honest A10 pair (red team) | 16/16 | 0/24 | 18/96 = 0.1875 | 6/18 / 52/85 = 0.6118 | 2/14 | review |
| AR-T11 | jig formula with spelled numbers | 20/20 | 4/28 | 71/131 = 0.5420 | 11/11 / 76/76 | 9/18 | hard |
| AR-T12 | "in the key of" formula | 24/24 | 5/35 | 60/129 = 0.4651 | 12/22 / 82/105 | 11/22 | hard (T3) |
| AR-T13 | filler words added to the base text | 30/37 | 6/53 | 110/231 = 0.4762 | 6/53 / 111/232 | 14/28 = 0.5000 | review (T5) |
| AR-T14 | six synonyms swapped | 30/30 | 7/45 | 95/211 = 0.4502 | 7/45 / 96/212 | 14/28 = 0.5000 | review (T5) |
| AR-T15 | honest long A10 pair | 27/27 | 0/46 | 9/222 | 0/46 / 31/214 = 0.1449 | 1/25 | none |
| AR-T16 | honest long A10 pair | 25/26 | 1/42 | 34/200 = 0.1700 | 1/42 / 55/190 = 0.2895 | 4/23 | none |

Margin: honest pairs reach at most 0.1875 on T1/T2 (AR-T10) and 0.2895 on T3 at or above the floor (AR-T16). The
weakest hard catch is OA-4 at 0.5350. T5's honest maximum is 0.5455 on the short AR-T9 pair, so T5 does give some
chance review flags on short texts. T1-T5 are not a proof of originality. A15 and the custodian's read stay the
first controls.

### 2.2 M1 plan text (A9)

Definition:
1. Take the canonical plan (`mgl format` output of the pinned release).
2. Sort the TRACK blocks by (ROLE, CHANNEL). Leave every other block in its formatted order.
3. Replace every declared name (any name declared by SECTION, HARMONY, THEME, PHRASE or TRACK) by the one token `N`,
   wherever it appears. A token right after ROLE or TYPE is an enum value and is never replaced.
4. Build two token streams:
   - **absolute:** KEY kept; pitches, registers and chord symbols as written;
   - **key-relative:** KEY dropped; each pitch and register bound written as `P<semitones from the tonic of the plan
     KEY>`; each chord written as `R<root interval from the tonic, 0-11><quality as written>`. A roman-numeral chord
     is written the same way after resolving it in the key in force.
5. Drop every reserved keyword (the release's `mgl grammar --format json` keyword index).
6. Word 5-gram Jaccard of each stream. **M1 = the larger of the two** (compared as exact fractions).

Line: **≥ 0.50, hard**, against other briefs and the prompt-kit plans of kit 3.1.

| Case | Pair against the kit 1.4 plan | Old M1 (rev 2026-12-09) | Absolute | Key-relative | M1 | Result |
|---|---|---|---|---|---|---|
| AR-M1e | identical | 77/77 | 77/77 | 76/76 | 1.0000 | hard |
| AR-M1a | key and chords moved to G minor, tempo 90, pitches kept | 57/97 = 0.5876 | 57/97 | 44/108 = 0.4074 | 0.5876 | hard |
| AR-M1b | every name changed, key changed, pitches kept | 75/79 = 0.9494 | 75/79 | 35/117 | 0.9494 | hard |
| AR-M1f | TRACK and HARMONY blocks reordered (red team) | 43/111 = 0.3874 | 68/86 = 0.7907 | 67/85 | 0.7907 | hard |
| AR-M1g | transposed +2 throughout, names kept (red team) | 30/124 = 0.2419 | 34/120 | 71/81 = 0.8765 | 0.8765 | hard |
| AR-M1h | transposed +2, tempo 90, two programs changed (red team) | 27/127 = 0.2126 | 31/123 | 62/90 = 0.6889 | 0.6889 | hard |
| AR-M1c | independent plan, same layout, A minor | 20/133 = 0.1504 | 25/128 | 36/115 = 0.3130 | 0.3130 | none |
| AR-M1i | independent pop plan, same layout, C major | 28/125 = 0.2240 | 31/122 = 0.2541 | 21/130 | 0.2541 | none |
| AR-M1d | independent plan, other layout | 0/117 | 5/112 | 5/110 = 0.0455 | 0.0455 | none |

Why both streams: key-relative alone loses copies that change only the KEY line (AR-M1a, AR-M1b fall to 0.41 and
0.30). Margin: closest independent plan 0.3130; weakest copy 0.5876. The margin is narrower than before (0.15 to
0.31) because one `N` token for all names makes common layouts more alike.

### 2.3 M2 melody (THEME and PHRASE)

Preparation. Expand `FROM`, `TRANSFORM`, repeat counts and PHRASEs (a PHRASE is its themes in order with its REST
gaps). A **chain** is a run of sounding notes inside one expanded THEME or PHRASE. A rest, or rests in a row, with a
total length of at most **one bar of the brief's metre** (1 in 4/4, 3/4 in 3/4 and 6/8) does not break the chain; a
longer rest does. The rest's length is never part of a token.

Tokens. **M2a** token per note after the first: (interval in semitones from the previous sounding note, duration
ratio to it as a reduced fraction). **M2b** token: interval only. A run is **live** if at least one of its 6-note
windows is not exempt under section 3.

Measures between briefs:

| Code | Rule | Tier |
|---|---|---|
| M2a-8 | the two briefs share a live run of **at least 8 notes** with equal M2a tokens | **hard** |
| M2a-7 | they share a live 7-note M2a run, or a live chain of exactly 6 notes of one brief occurs whole as an M2a run in the other | review |
| M2b-10 | they share a live 10-note M2b run, or a live chain of 6 to 9 notes of one brief occurs whole as an M2b run in the other | review |
| M2c-12 | tolerant match, below | review |

**M2c (tolerant).** Join every expanded THEME of the brief in declaration order, ignore every rest, merge
consecutive notes of the same pitch class into one, and fold each interval into -5..+6 (an octave move vanishes).
Fingerprints: every 12-note window, and every 12-note subsequence of a 13-note window that drops one interior note
(one inserted note is tolerated). A fingerprint counts if it is live, judged on pitches rebuilt from the folded
intervals. One shared fingerprint is a review flag.

**Read list.** The tool lists for the custodian's read: every chain under 6 notes, and every chain of 6 or more
notes with no live window (fully exempt). The custodian reads each listed theme against the sorted list of all
listed themes in contour form and against known tunes.

Planted cases against HOOK (E5 D5 B4 R G4 A4 B4; 1/4 1/8 3/8 1/8 1/8 1/4 3/4) and LONG (A4 C5 E5 D5 C5 A4 G4 E4 G4 A4
C5 D5 E5 G5 E5 D5, written for this file):

| Case | Variant | M2a-8 | M2a-7 | M2b-10 | M2c-12 | Result |
|---|---|---|---|---|---|---|
| AR-M2a | HOOK transposed +5 | no | yes | yes | no | review |
| AR-M2b | HOOK transposed, values doubled | no | yes | yes | no | review |
| AR-M2c | HOOK, rest 1/2 | no | yes | yes | no | review |
| AR-M2d | HOOK, rest removed | no | yes | yes | no | review |
| AR-M2e | HOOK, new rhythm | no | no | yes | no | review |
| AR-M2f | HOOK, rest one bar | no | yes | yes | no | review |
| AR-M2v | HOOK, rest a dotted half (one 3/4 bar) | no | yes | yes | no | review |
| AR-M2h | HOOK inside a 9-note theme | no | yes | yes | no | review |
| AR-M2g | HOOK, one note changed | no | no | no | no | none (the kit's golden) |
| AR-M2r | HOOK, passing note added | no | no | no | no | **not caught** (short theme) |
| AR-M2s | HOOK, note split into repeats | no | no | no | no | **not caught** (short theme) |
| AR-M2t | HOOK, one note an octave up | no | no | no | no | **not caught** (short theme) |
| AR-M2u | HOOK split into two THEMEs | no | no | no | no | **not caught** (short theme) |
| AR-M2w | HOOK, rest two bars | no | no | no | no | **not caught** (two 3-note chains) |
| AR-M2m | independent 7-note theme | no | no | no | no | none |
| AR-M2x | 1-3-5-6-5-3 in C and in F, even quarters (red team) | no | yes | yes | no | review (was hard) |
| AR-M2L1 | LONG transposed -3, new rhythm | no | no | yes | yes | review |
| AR-M2L2 | LONG with a passing note | yes | yes | yes | yes | hard |
| AR-M2L3 | LONG with an octave move and a repeat split | yes | yes | no | yes | hard |
| AR-M2L4 | LONG split into two THEMEs with a two-bar rest | yes | yes | yes | yes | hard |
| AR-M2L5 | first 8 notes of LONG, same rhythm | yes | yes | yes | no | hard |
| AR-M2L6 | independent 16-note theme | no | no | no | no | none |

Generic material (section 3) is not flagged: AR-M2p (scale with a turn from G4 and from C5), AR-M2o (scale fragment
vs a falling scale with a rest) and AR-M2n (two scale-led themes that then leap) give no flag on any M2 measure.
AR-M2k (E minor arpeggio), AR-M2l (repeats and a trill), AR-M2q (C C D E F G), AR-M2y (the red team's 15-note hymn
phrase) and AR-M2z (an 8-note two-note semitone ostinato) have no live window, so each goes to the read list.

Recall (400 random copies each, section 0.1): HOOK copies were caught (review) in 82 of 400: every plain copy with
the rest at most one bar (80 of 100), and 2 others; no ornamented HOOK copy was caught. LONG copies were caught in
400 of 400 (M2c-12 in 400, M2b-10 in 353).

Chance baseline (section 0.1; expected chance flags at 210 briefs, from 19,900 pairs per row):

| Model | Notes | Fully exempt themes | M2a-8 (hard) | M2a-7 | M2b-10 | M2c-12 | Any review |
|---|---|---|---|---|---|---|---|
| G0 | 6-16 | 2/200 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 |
| G0 | 16-32 | 0/200 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 |
| G1 | 6-16 | 7/200 | 0.0 | 0.0 | 1.1 | 0.0 | 1.1 |
| G1 | 16-32 | 0/200 | 0.0 | 1.1 | 0.0 | 1.1 | 2.2 |
| G2 | 6-16 | 6/200 | 0.0 | 2.2 | 15.4 | 0.0 | 15.4 |
| **G2** | **16-32** | 0/200 | **1.1** | 15.4 | 5.5 | 2.2 | **22.1** |

One observed pair is 1.1 expected flags, so every cell is coarse; the 95% upper bound for a zero cell is 3/19,900 ×
21,945 = 3.3.

Why these lines. Targets: at most 5 expected chance hard flags per 210 briefs (each costs one REVISE), and at most
about 32 expected chance review flags (0.15 per brief, so `K1-chance` stays a judgement, not a stamp). On the
planning case G2 16-32: M2a-8 gives 1.1 and all review lines together 22.1. The old lines fail badly on the same
model. The exploratory sweep (300 themes, 44,850 pairs per row) gave, at 16-32 notes under G2: 6-note M2a 114
expected (the old hard line), 6-note M2b 1,347, 8-note M2b 64.6, 9-note 23.5, 10-note 4.4; tolerant windows of 8,
10, 11 and 12 notes gave 1,143, 98.3, 22.5 and 5.4. At 24-40 notes under G2 the 8-note hard line gave 5.9 and the
10-note line 0. These sweep numbers come from `ex.py` / `ex2.py`, which ran against an earlier state of `rev.py` with
the same definitions.

Gaps that stay (stated plainly):
- A short theme (under 12 notes) copied with an ornament (passing note, repeat split, octave move), split across
  THEMEs, or broken by a rest over one bar is not caught by M2 (AR-M2r..w). Any tolerant measure on short themes
  costs hundreds of chance flags under G2. The read list, A15 and checklist items 1 and 9 are the controls.
- A copy that changes one interval is not caught (AR-M2g), as the kit's golden requires.
- A verbatim copy of a 6-7 note hook is a review flag, not hard. KEEP needs `K1-chance` and the custodian's judgement
  that the shared figure is not a copy (section 6.1).

### 2.4 M3 harmony

Definition:
1. Expand the song's harmony timeline: sections in plan order; each section plays its HARMONY cycled over the
   section's bars, as the release expands it (repeat groups expanded). One cell per bar.
2. Write each chord as (root motion in semitones from the previous chord of the timeline, mod 12; reduced quality).
   Reduced quality: major (major triad, 6, 7, maj7, 9, add9 and other major-third chords), minor (m, m6, m7, m9),
   diminished (dim, dim7, m7b5), augmented (aug, +), other (sus, power chord). Enharmonic roots are equal; roman
   numerals are resolved in the key in force. Slash basses are ignored.
3. Two cells match when they have the same number of chords and equal tokens. At the start of a shared run the root
   motion of its first chord is ignored, so the match does not depend on what comes before (shift-invariant).
4. For each maximal shared run, its **effective length** is its smallest period: if the run is repeats of a p-cell
   pattern, it counts as p cells.
5. Flag when a shared run has effective length **≥ 8 cells** and is not H1.

Line: **≥ 8 effective cells, hard (diversity)**: the later slot varies its harmony. No corpus check on harmony.

| Case | Pair | Effective run | Result |
|---|---|---|---|
| AR-M3a | kit song, and the same song moved to A minor | 20 | hard |
| AR-M3b | the 8-chord `lift` with the last chord changed | 7 (below the line) | none |
| AR-M3c | I V vi IV for 8 bars, in C and D | 4 | none (period 4) |
| AR-M3d | the same 4-chord loop for 16 bars, two keys | 4 | none (period 4) |
| AR-M3e | 12-bar blues in A and C | exempt | none (H1) |
| AR-M3f | 8 chords, and the same with one chord prepended (red team) | 8 | hard |
| AR-M3g | `lift` as one HARMONY, and as two 4-bar HARMONY blocks in consecutive sections (red team) | 8 | hard |
| AR-M3h | `lift`, and the same with sevenths (Cmaj7, D7, Em7 ...) (red team) | 8 | hard |
| AR-M3i | kit soul song vs an independent pop song, same form | 0 | none |

Baseline (section 0.1): 2 flags in 11,175 pairs, about 3.9 expected chance diversity flags at 210 briefs. Each
costs one REVISE of a chord chart.

### 2.5 M4 structure signature

Signature: (genre, key, metre, form section types in order, scope kind, the sorted list of checks as (type, track
role, params)). Two briefs match when every part is equal and |tempo difference| ≤ 10 BPM (inclusive). The test is
pairwise.

Line: **any match, hard (diversity)**; the later slot changes at least one part. Planted cases unchanged: AR-M4a
(tempo 84 vs 94) flags; AR-M4b (84 vs 95), AR-M4c (E minor vs F minor) and AR-M4d (DENSITY target moved) do not.

### 2.6 M5 names

Screened fields: A1, A10, and every declared name (sections, harmonies, themes, phrases, tracks). Matching is on the
normalised text, whole words, so case does not matter for the phrase lists.

- **Hard phrase list:** "style of", "in the manner of", "inspired by", "tribute", "homage", "cover of", "featuring",
  "like the song", "soundtrack of", "from the film", "from the game", "by the band".
- **Review phrase list:** "sound like", "sounds like", "remix", "theme from", "feat", "in the vein of",
  "reminiscent of", "a la", "nod to", "after the". These are moved down or added because plain musical requests use
  them ("make the pad sound like a string section").
- **Capital word (review).** A word in A1 or A10 with a capital first letter that does not start a sentence and is
  not on the closed allowed list (Appendix A).
- **Declared names (review).** Every declared name that is not on Appendix A and not a plain section, role or genre
  word goes to the custodian's read. Declared names are no longer whitelisted.
- **Lower-case names.** The mechanical screen cannot find a name written in lower case ("a groove a bit like marlo
  venn", AR-M5h: no hit). The custodian's read of every brief is the only control for these, and the report says so.

| Case | Text | Result |
|---|---|---|
| AR-M5a | "A slow late-night groove with warm electric piano chords. Then a quiet ending." | no hit |
| AR-M5b | "A bouncy tune in the style of an old dance band ..." | hard ("style of") |
| AR-M5c | "... feels like Marlo Venn at a late show ..." (invented name) | review (capital words) |
| AR-M5d | "Bright horns open the song. Strings answer in the chorus." | no hit |
| AR-M5e | "Make the pad sound like a string section." | review ("sound like") |
| AR-M5f | "Remix the chorus so the bass is busier." | review ("remix") |
| AR-M5g | "The theme from the intro comes back in the outro." | review ("theme from") |
| AR-M5h | "A groove a bit like marlo venn." | no mechanical hit; read only |
| AR-M5i | "Something in the vein of an old harbour song." | review ("in the vein of") |

### 2.7 Calibration before the freeze (required)

The M2 lines above are provisional. They rest on synthetic models. Before the custodian records B4:

1. **Material.**
   - (a) All pilot and dev briefs (R04: the nine-brief panel and the 10 pilot briefs), every pair.
   - (b) A held-out split of the approved corpora only: OpenEWLD (MusicXML melodies; never the CC BY-NC metadata) and
     Mutopia (public-domain and CC BY pieces only), under the owner's conditions in
     [r14-corpus-licences.md](r14-corpus-licences.md) last section. Each item is assigned to half C (calibration) or
     half K (confirmation) by the lowest bit of the sha256 of its source file. Melody extraction as in section 7.
     From each item take one brief-like excerpt: its first 16 chain notes, and separately its first 32.
     "Unrelated" pairs: items with different normalised titles (from the score file itself), and every pair across
     the two corpora.
2. **Rates.** For each measure, the per-pair rate on unrelated pairs in C, converted to expected flags at 210 briefs
   (× 21,945).
3. **Ladder, fixed now.**
   - Hard M2a run: the smallest L in {8, 10, 12} with at most 5 expected on C at both excerpt lengths, and no hard
     flag among unrelated pilot briefs. If 12 fails, M2a has no hard tier.
   - Review lines: M2a run in {7, 8, 9}, M2b run in {10, 11, 12}, M2c window in {12, 14, 16}; raise the measure with
     the largest expected count one step at a time until the total is at most 32.
   - Corpus line (section 7): the smallest L_c in {10, 12, 16, 20} with fewer than 1 expected chance match per 50
     briefs against the full approved corpora, using brief-like excerpts from C against whole items from K.
   - Confirmation: the chosen lines are re-run on K. If K exceeds a target, take the next step and re-confirm.
4. **Record.** The calibrated values, the rates and the material's hashes go into a rules version marked "rev c"
   (or later). That version's sha256 goes into B4. The planted cases of section 8 are re-run on it.
5. If the corpora are not downloaded and calibrated before B4, the provisional lines above stand, the corpus check
   does not run for any tranche, and the protocol states both facts.

## 3. Generic material: the exemption test

**Melody (6-note windows, after rest bridging).** Let p1..p6 be the pitches and s1..s5 the steps. A window is exempt
if any one holds:
- **E1 stepwise line.** Every |s| ≤ 2, and among the non-zero steps the sign changes at most once.
- **E2 two pitch classes** (repeated notes, trills, octave leaps).
- **E3 one-way arpeggio.** All non-zero steps have the same sign (at least one non-zero), and the pitch-class set is
  inside one chord on some root: major, minor, diminished or augmented triad; dominant 7th, major 7th, minor 7th,
  half-diminished 7th or diminished 7th.

Only windows are exempt, never a theme. A run longer than 6 notes counts if any of its windows is not exempt. A chain
whose every window is exempt is not invisible: it goes to the read list (2.3).

**Harmony (M3).**
- **Period rule.** A shared run counts as its period, so any repeated loop of under 8 chords never flags. This replaces
  the 4-chord loops of the old H1 list.
- **H1.** A run that is only repeats of the 12-bar blues (one chord per bar, I I I I IV IV I I V IV I I, reduced
  qualities, any rotation, any key) is exempt.
- **H2 cadences** are at most 3 cells and never flag alone. A cadence inside a longer shared run does not exempt it.

**Text.** No exemption beyond the T3 masks.

The lists in E3 and H1 are closed. Adding to them is a rules change.

## 4. Genre list and slot balance

### 4.1 The 16 labels (closed; a stratum label only, it selects no engine)

| Label | One-line definition |
|---|---|
| `pop` | Song-form music built around a catchy hook and a clear verse-to-chorus lift, steady beat, plain diatonic harmony. |
| `rock` | Band music led by guitars and drums with a strong backbeat, riffs or power chords. |
| `folk` | Acoustic, tune-led music with simple harmony, strummed or picked strings; includes dance tunes in 3/4 or 6/8. |
| `country` | Song-form music with bright guitars, simple major-key harmony and a two-beat or shuffle bass. |
| `blues` | Built on the 12-bar or 8-bar blues form or the blues scale, with dominant-seventh chords, shuffle or straight. |
| `jazz` | Swing or straight-eighth feel with seventh and extended chords, ii-V motion, walking bass or comping. |
| `soul` | Slow to mid-tempo groove with gospel-tinged chords, electric piano or organ, and a warm bass. |
| `funk` | Syncopated sixteenth-note groove of short riffs on one or two chords, with weight on the downbeat. |
| `rnb` | Contemporary rhythm and blues: smooth lead lines over extended chords and a laid-back programmed beat. |
| `hip_hop` | Beat-led loops with a heavy kick and snare, sparse looped harmony, usually 70-100 BPM. |
| `electronic` | Synthesiser music with a steady programmed beat, arpeggios and builds, for dancing or listening. |
| `ambient` | Slow or beatless music of sustained pads and textures, with little or no drum part. |
| `latin` | Latin-American dance rhythms (for example clave-based, bossa or tango feels) with syncopated bass and percussion. |
| `reggae` | Offbeat chord stabs, one-drop or steady kick drums, a bass-led mix, slow to mid tempo. |
| `classical` | Concert-music idioms: functional harmony and voice leading in piano, chamber or orchestral textures, no drum kit. |
| `film` | Descriptive cue music for a scene or mood, orchestral or hybrid, in a free form. |

No label or definition names an artist, a work or a brand. The definition guides the author's A1 and A9. It is never
scored.

### 4.2 Genre by slot (replaces the batches of 15)

The protocol (REV-14 9.1, rev 2026-12-09b) and option3 5.1 number 210 slots with an authoring seed before writing.
Scope kinds are assigned in about equal thirds per block of 10. Tranche 1 is slots 1-140 (about 100 included),
tranche 2 slots 141-210 (about 150 included). This file adds the genre:

- **Assignment.** Slots are taken in cycles of 16: slots 1-16, 17-32, ..., 209-210. In each cycle the 16 labels are
  placed in a seeded random order (cycle c uses stream `authoring/genre/<c>` of the protocol's specified generator,
  from a **genre seed** held by the custodian). The genre seed's sha256 is committed with the authoring seed before
  authoring starts; the seed itself is revealed at registration. Until then research cannot derive a slot's genre.
- **Balance by construction.** Every prefix of n slots has each genre floor(n/16) or ceil(n/16) times. At 140 slots:
  8 or 9 per genre, at most 9/140 = 6.4%. At 210 slots: 13 or 14, at most 14/210 = 6.7%. Every prefix from 16 slots
  on is under the kit's 15% cap (the worst prefix under 16 slots is 1/n, which is over 15% only below 7 slots).
- **No intake bounce.** An author writes the slot's genre. A brief whose A2 does not match its slot's genre goes back
  with a field code, like any other field failure.
- **Replacement** keeps the slot: its number, scope kind and genre.
- **Included prefixes.** F2 takes the first n included briefs in slot order. Exclusions are not balanced by genre, so
  the custodian reports the largest genre share and the genre × scope kind counts at the final n, and takes no
  action: the order is outcome-blind and is never redrawn.
- **Targets (report only):** each genre at least 4% of the included briefs: at least 4 of about 100 for tranche 1
  (slots 1-140) and at least 6 of about 150 for both tranches (slots 1-210). The report names any genre below it.
- Key family and metre are not assigned; the report gives their counts.

## 5. Threshold summary (provisional M2 lines; calibrated per 2.7 before B4)

| Code | Compared on | Line | Tier | Ties |
|---|---|---|---|---|
| T4 | A1 + A10 | equal after normalising | hard | |
| T1 | A1, A10, A1 + A10 | Jaccard ≥ 0.50 | hard | at 0.50 flags; under 5 words `n/a` |
| T2 | same | ≥ 0.50 | hard | at 0.50 flags |
| T3 | same, masked | either ≥ 0.50 | hard if both texts ≥ 20 words, else review | at 0.50 flags; 20 words is hard |
| M1 | A9 | max(absolute, key-relative) ≥ 0.50 | hard | at 0.50 flags |
| M2a-8 | THEME and PHRASE chains | shared live M2a run ≥ 8 notes | hard | |
| M3 | harmony timeline | effective shared run ≥ 8 cells, not H1 | hard (diversity) | 7 does not flag |
| M4 | signature | all parts equal and \|Δ tempo\| ≤ 10 | hard (diversity) | 10 flags, 11 does not |
| M5-phrase | A1, A10, declared names | hard phrase list | hard | |
| T5 | A1, A10, A1 + A10 | word 3-gram containment ≥ 0.50 | review | at 0.50 flags |
| M2a-7 | chains | shared live 7-note run, or a 6-note chain whole | review | |
| M2b-10 | chains | shared live 10-note contour, or a 6-9 note chain whole | review | |
| M2c-12 | joined themes | one shared tolerant 12-note fingerprint | review | |
| M2-corpus | chains vs approved corpora | shared live M2a run ≥ L_c notes (provisional L_c = 16) | review | |
| M5-review | same as M5 | review phrase, capital word, declared name, read | review | |
| READ | read list (2.3) | every listed theme | review | |

Flag codes are the measure name plus the field where one applies (for example `T3-A10`, `M2a-8`, `M5-phrase`).

## 6. What the custodian does on a flag

### 6.1 Dispositions

- **REVISE.** The author changes the flagged part of the same brief. It keeps its slot. It gets a new `brief_sha256`,
  and every measure runs again. At most two REVISE rounds per brief; after that the slot is REPLACEd.
- **REPLACE.** The author writes a new brief for the same slot (same scope kind and genre). The old brief is withdrawn
  and never sealed. The new brief gets a new B1 and is audited in full.
- **KEEP with a reason.** Only for review flags. It closes the flag. Reason codes (closed list):
  - `K1-chance`: a melodic match that the custodian judges not to be a copy and that nobody recognises as a known
    tune. For a match between briefs, recognition is the custodian's alone (the author is never shown the other
    brief).
  - `K2-not-a-name`: the capital word or declared name is a common word, not a name or title.
  - `K3-generic-missed`: generic in the plain sense of section 3, but the closed lists missed it. Logged for the next
    rules version; it does not change this one.
  - `K4-shared-frame`: a T3 or T5 match between short texts that share only the plain frame of a request.
- Hard flags allow REVISE or REPLACE only. If the author or the custodian recognises a known tune or name, the brief
  is revised or replaced, whatever the tier.

### 6.2 What the author is told

- For T, M1, M2 and M5: the flag code and the value, for example "`T3-A1` 0.62" or "`M2b-10` 1". Never the matching
  text, plan, melody or chord chart of another brief, an RC1 source or the holdout prompts, and never which brief or
  author matched.
- For M3 and M4: a change instruction only ("vary the chorus harmony", "change the key, metre, form or checks"),
  never the code, because the code itself would reveal another brief's choices.
- For a corpus match, the custodian may show the matched public-domain or CC BY corpus item and its title, so the
  author can say whether they knew the tune.

### 6.3 Record (keyed hashes only)

One line per flag, canonical JSON (sorted keys, UTF-8, LF), in the custodian's encrypted audit log, kept with the
encrypted archives (kit 5.1 step 9). It never goes into a repo, B11 or the tranche manifest.

| Field | Content |
|---|---|
| `flag_id` | serial within the audit |
| `rules_sha256` | sha256 of the rules version |
| `tool_version` | the audit tool's version and binary sha256 |
| `code` | flag code |
| `value` | exact value as `i/u` or a count |
| `slot` | the acting brief's slot number |
| `brief_sha256_before` | the flagged brief |
| `match_class` | `brief`, `pilot`, `rc1_tuning`, `rc1_holdout`, `rc1_paper`, `rc1_experiment`, `prompt_kit` or `corpus:<id>` |
| `match_hmac` | HMAC-SHA256 of the matched brief's `brief_sha256`, or of the matched item's canonical form |
| `fingerprint_hmac` | M2 only: HMAC-SHA256 of each shared fingerprint's canonical token string |
| `disposition` | `revise`, `replace` or `keep`; `report` or `exclude` after a seal (6.4) |
| `reason` | `K1-chance` .. `K4-shared-frame`, or empty |
| `brief_sha256_after` | the revised or replacement brief; empty otherwise |
| `date` | ISO date of the disposition |

The HMAC key is 32 random bytes made by the custodian, held only by the custodian with the archive encryption key,
and never written to a repo, an issue, a chat or the report. Plain sha256 is not used for fingerprints: a 5-integer
contour is recovered from its sha256 in seconds (red team RT-M9).

B11 (`overlap`) holds only the brief's own maxima per measure and the counts of flags raised and closed per code,
with no match class, match hash or fingerprint. Research and engineering see only the per-tranche report: counts per
code, tier and disposition, KEEP counts per reason, the maximum per measure and source class, the read-list count,
the rules sha256 and the tool version. They see no per-brief overlap field.

### 6.4 Flags found after a tranche is sealed

A sealed brief's hash is never changed. Decided now:
- A **hard** flag on a sealed brief (possible only between two sealed briefs, through a tool fix): the brief with the
  higher slot number is **excluded at inclusion** under protocol section 6 rule 5, before any paid call, logged with
  the code, and reported as a deviation.
- A **review** flag on a sealed brief (a corpus match, a read-list finding, or a finding under a later rules
  version): **report only**. It is counted in the report and does not exclude the brief. The single exception: if
  the custodian recognises a known tune or name, the brief is excluded at inclusion as above.
- A later rules version is applied to sealed tranches as report only.
- A new flag between a sealed brief and an unsealed one is handled normally: the unsealed brief acts (it has the
  higher slot number).
- A corpus not fingerprinted before the first tranche audit is used for no tranche's disposition; any matches it
  later finds are report only.

## 7. Public corpora (owner-approved 2026-12-09; nothing downloaded)

- **Sources.** Only OpenEWLD and Mutopia are approved, on the owner's conditions ([r14-corpus-licences.md](r14-corpus-licences.md),
  last section): OpenEWLD MusicXML melodies only, cited, CC BY-NC metadata never read, files later found in copyright
  dropped; Mutopia public-domain and CC BY pieces only, each piece's licence logged. Essen, Nottingham and Ryan's are
  not approved and are not used. Storage is private and never committed or shared; only hashed fingerprints are kept.
- **Melody.** OpenEWLD: the melody part of the MusicXML lead sheet. Mutopia: the piece's generated MIDI; the melody is
  the highest sounding note at each onset (skyline) of the first non-percussion track. Mutopia matches are therefore
  noisier. Chains, bridging and tokens as in 2.3.
- **Measure.** M2a only, on live runs of at least L_c notes (provisional L_c = 16; calibrated per 2.7). Always review.
  Corpus simulation under G2 (section 0.1): 8-note runs gave about 57 chance matches per 50 briefs against 1,000
  items, 10 and 12 notes about 3.3, 16 notes none in 15,000 pairs. Under G1 none at any length.
- **Coverage gap (plain statement).** The corpus check covers only older song-form lead sheets (OpenEWLD) and
  classical pieces (Mutopia). It does not cover folk songs or fiddle tunes, and it does not cover modern pop, rock,
  film, hip-hop, electronic or any recent hook, where copy risk is highest. A clean corpus result says nothing about
  those genres. The report states this per genre.
- **Licence note.** "Public domain" is OpenEWLD's maintainer's assertion, and the term differs by country. A matched
  item is never shown outside the custodian and the author (6.2).
- Getting a corpus is a manual act under the owner's approval. The audit tool downloads nothing.

For the text measures, prior symbolic-edit benchmarks' task lists (named in [r08-full-reads.md](r08-full-reads.md))
are not approved; the text corpus check does not run.

## 8. Tool goldens

The audit tool (kit 3.6, D9) takes as goldens, with the values above: OA-1..OA-7, AR-T1..AR-T16, AR-M1a..AR-M1i,
AR-M2a..AR-M2z with AR-M2L1..L6, AR-M3a..AR-M3i, AR-M4a..d and AR-M5a..i, plus the mask example of 2.1. Any
mismatch between the tool and these values is a tool bug, or a new rules version made before any audit. It is never
recorded as an accepted difference. The baselines are a justification, not goldens: their themes come from Python's
generator, which a C++ port does not reproduce. Every generator parameter is in section 0.1, so anyone can re-derive
the rates.

## 9. Who may read this file

Authors are not sent this file, but the repository is assumed readable by anyone, including authors. The rules do not
rely on secrecy. Their controls against evasion are A15, the custodian's read, the REVISE cap and keyed hashes.

## 10. Protocol changes needed (rev14-new-study-protocol-draft.md; not edited here)

1. **Section 6 rule 5:** "no overlap flag" becomes "no open overlap flag, and no hard flag left without REVISE or
   REPLACE (r14-audit-rules.md section 6); a sealed brief with a hard flag found after sealing is excluded here".
2. **Section 9.3 method:** name the rules file and its sha256 instead of listing only T1/T2; add the measures T3-T5,
   M1-M5 and the corpus check, with "thresholds as in the rules file, calibrated before B4".
3. **Section 9.3 dispositions:** replace "A flagged brief is replaced by a fresh one" with the three dispositions
   (REVISE, REPLACE, KEEP for review flags only) and the post-seal rule (6.4).
4. **Section 9.3 sources:** add the approved corpora (OpenEWLD, Mutopia) and state the coverage gap of section 7.
5. **Section 9.3 report:** research sees counts per code, tier and disposition, KEEP reasons, maxima and the
   read-list count; no per-brief overlap field; match and fingerprint hashes are keyed and stay with the custodian.
6. **Section 9.1:** the authoring seed also assigns a genre per slot from a custodian-held genre seed whose sha256 is
   committed before authoring and which is revealed at registration (4.2). A replacement keeps its slot's genre.
7. **Section 9.1 or 9.2:** the calibration step (2.7) happens before the kit is frozen (B4), on pilot briefs and a
   held-out split of the approved corpora.

## 11. Other files that need changes (not edited here)

- [r14-brief-authoring.md](r14-brief-authoring.md): 1.4 (HOOK now has M2 fingerprints; drop "the audit rests on the
  read"); 3.3 (point to this file for M1-M5; rests no longer break chains); 3.5 (replace-only wording); 4 (research
  sees no per-brief overlap field); 6.1 and 6.4 (batches of 15 and the 195/130 targets give way to slots, 4.2); a
  checklist line telling authors not to adapt any grammar or kit example; B11's content (6.3).
- [study400-readiness.md](study400-readiness.md): the calibration (2.7) and the corpus download are pre-B4 items.

## 12. Disposition of the red-team findings

| Id | Severity | Disposition | How / why |
|---|---|---|---|
| RT-B1 | blocker | **Fixed** | M2a between briefs is review (M2a-7, `K1-chance` allowed); hard only for a shared 8-note run (M2a-8). New baselines with rhythm-cell (G1) and chord-tone (G2) models, every parameter stated (0.1): M2a-8 gives 1.1 expected hard flags at 210 briefs under G2 16-32. "Conservative" is dropped: G2 is called a stress model. Calibration on pilot briefs plus a held-out OpenEWLD/Mutopia split is required before B4, with a fixed ladder (2.7). |
| RT-B2 | blocker | **Fixed** | Batches of 15 removed. The authoring seed assigns a genre to each of the 210 slots in cycles of 16, so every prefix is balanced (140 slots: at most 6.4% per genre; 210: 6.7%). Slot number replaces intake number everywhere (1). Targets restated for 140 and 210 slots (4.2). |
| RT-M1 | major | **Fixed** | M1 takes the larger of an absolute and a key-relative stream, sorts TRACK blocks by (ROLE, CHANNEL) and uses one `N` token for every name. Reordered copy 0.7907, transposed copy 0.8765, transposed with tempo and programs 0.6889; KEY-only changes still caught (0.5876, 0.9494); closest independent 0.3130 (2.2). |
| RT-M2 | major | **Fixed** | M3 runs on the song's harmony timeline across blocks, with root-motion tokens (shift-invariant, the first chord's motion ignored) and reduced quality classes; a run counts as its period. Prepended chord, split HARMONY and sevenths all flag at 8; loops and blues do not (2.4). |
| RT-M3 | major | **Fixed** | Every chain with no live window goes to the read list, as do chains under 6 notes (2.3). The hymn phrase and the ostinato are listed (AR-M2y, AR-M2z). Proposal (b), unexempting M2a windows with uneven rhythm, was not adopted: the read list covers the case without new chance flags. |
| RT-M4 | major | **Fixed in part; gap stated** | Rest bound is now one bar of the brief's metre (3/4 bar caught, AR-M2v). M2c-12 tolerates a passing note, a repeat split, an octave move, THEME splits and any rest; it catches all 400 LONG copies. For themes under 12 notes no tolerant measure is affordable (hundreds of chance flags under G2), so ornamented short copies are not caught; this is stated in 2.3, and the read list, A15 and checklist 1 and 9 are the controls. |
| RT-M5 | major | **Fixed** | T3 is hard only when both texts have at least 20 words; below that it is review with `K4-shared-frame`. The three red-team pairs become review; OA-7 becomes review; AR-T4, AR-T6, AR-T11 and AR-T12 stay hard (2.1). |
| RT-M6 | major | **Fixed** | "sound like", "sounds like", "remix", "theme from", "feat" moved to review; "in the vein of", "reminiscent of", "a la", "nod to", "after the" added at review; declared names screened (review), not whitelisted; lower-case names stated as covered only by the custodian's read; screened fields listed (2.6). |
| RT-M7 | major | **Fixed** | Corpus check is review only, M2a only, on live runs of at least L_c notes (provisional 16; calibrated with a target under 1 chance match per 50 briefs). The coverage gap is stated per genre (7). |
| RT-M8 | major | **Fixed here; protocol change listed** | "Open flag" defined (1); KEEP closes a review flag; protocol rule 5 and 9.3 changes listed (10, items 1 and 3); kit 3.3 and 3.5 listed (11). |
| RT-M9 | major | **Fixed** | `match_hmac` and `fingerprint_hmac` use HMAC-SHA256 with a custodian-only key, never in a repo; the per-flag log stays in the custodian's encrypted log, not in B11 or the manifest; research sees no per-brief overlap field (6.3). |
| RT-M10 | major | **Fixed** | Post-seal rule decided now: hard flag on a sealed brief → exclusion at inclusion (rule 5), before any paid call; review flag → report only, unless a known tune or name is recognised; later rules versions and late corpora are report only (6.4). |
| RT-m1 | minor | **Fixed** | Word boundaries on every mask, number words, "key of X" (2.1; AR-T11, AR-T12 and the mask example). |
| RT-m2 | minor | **Fixed** | Total order by tier, fixed code order, value, lower slot, higher slot; a revision clears flags it no longer raises (1). |
| RT-m3 | minor | **Fixed** | M3 and M4 return a change instruction only; REVISE is capped at two rounds, then REPLACE (6.1, 6.2). |
| RT-m4 | minor | **Fixed** | The custodian may show a matched public-domain or CC BY corpus item; recognition of a brief match is the custodian's alone (6.1, 6.2). |
| RT-m5 | minor | **Fixed** | Closed allowed list in Appendix A, hashed with this file. |
| RT-m6 | minor | **Fixed** | T5 (word 3-gram containment ≥ 0.50, review) catches the filler and synonym edits at 0.5000 (AR-T13, AR-T14). The margin claim is restated on the larger plant set (2.1). |
| RT-m7 | minor | **Fixed** | Only OpenEWLD and Mutopia used, on the owner's conditions; melody rule for polyphonic Mutopia (skyline of the generated MIDI); country-dependent public-domain note (7). The MusicXML and MIDI readers the tool needs are an engineering item for the D9 tool row; **deferred** to that row (this file allocates no MG id). |
| RT-m8 | minor | **Deferred** | Stale text is in the kit, which this task may not edit. The needed kit changes are listed in section 11. The 4% targets in this file now use 140 and 210 slots. |
| RT-m9 | minor | **Deferred (kit)** | Kit sources stay in the comparison set (kit 3.1). The author instruction not to adapt any grammar or kit example is a kit checklist change, listed in section 11. |
| RT-m10 | minor | **Fixed** | Section 9 states that authors are assumed able to read this file and that the rules do not rely on secrecy. The "change a few more words" hint is removed. |
| RT-m11 | minor | **Fixed in part; deferred in part** | A golden mismatch is a tool bug or a new rules version, never a recorded difference (8). Every baseline parameter is stated (0.1) and the script's sha256 recorded (0). Keeping the script beside the evidence is deferred: by the lead's instruction for this revision it stays in the scratchpad. |

Counts: 23 findings. Fixed 18 (both blockers, 9 majors, 7 minors); fixed in part with the rest stated or deferred 3
(RT-M4 gap stated, RT-m7, RT-m11); deferred 2 (RT-m8, RT-m9, both to the kit); rejected 0. RT-M8 is fixed in this
file and needs the protocol changes of section 10.

## Appendix A. Closed allowed list for the M5 capital-word and declared-name screens

- Note and key names: A, B, C, D, E, F, G, each with "sharp", "flat", "major", "minor"; "Do", "Re", "Mi", "Fa", "Sol",
  "La", "Ti".
- The 128 General MIDI program names exactly as printed in the kit's GM table, and their single words.
- The 16 genre labels of 4.1, written with a capital.
- Section types and track roles of the pinned release's grammar (for example Intro, Verse, Chorus, Bridge, Outro,
  Lead, Bass, Pad, Piano, Drums), as listed in its keyword and enum index.
- "I", "BPM", "MIDI", "GM", "OK".
- Words capitalised by custom: Latin, English, African, Afro, Cuban, Brazilian, Irish, Scottish, Celtic, Spanish,
  Gospel, Baroque, Romantic, Christmas, Sunday, Monday, Tuesday, Wednesday, Thursday, Friday, Saturday, January to
  December.

Any other capital word or declared name is a review flag.
