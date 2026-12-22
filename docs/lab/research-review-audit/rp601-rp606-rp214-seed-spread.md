# RP-606, RP-601 and RP-214: how large are effects against the spread between seeds?

Offline, 0 USD, no model or network call. Exploratory: no registered entry, no claim that one song or engine is better
than another, and nothing was listened to. A metric value says nothing about quality. The part up to "Results" was
written before the first real result (2026-12-22, 15:20 EST).

## Questions

- **RP-214.** How much do 12 fixed metrics change with the seed on the four album plans, beside the 24 plans of E09?
- **RP-606.** Someone changes one plan field. How large is the change in the notes, divided by the spread between seeds?
- **RP-601.** Two engines are compared on one metric with one seed. How often is the order the wrong way round, and how
  many seeds give the right order in 95% of tries?

## Program and inputs

- Drop `build-proto-a9fe87a1e0` (not gated). Copies checked against its SHA256SUMS: `midigenesis.exe` `6bb82e9b845e3438...`,
  `midigenesis_ws.exe` `1de19ec2948aa868...` (full values in `common.py`, checked at every start).
- One shared set of 28 songs: the 24 plans `tests/fixtures/r6/main/songs/main-NN.mgl` and the 4 plans in
  `tests/fixtures/album` (album-1 to album-4 in file order). Hash list `inputs.sha256`:
  `0cb8674185d0413322f74d61f56c5ad639c240ed6e8d405fb94d6358d7a0d634`. None of them has a TENSION or CADENCE line.
- Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-7/`. One program at a time, 120 s limit, batches of about a minute that
  start only when the QUIET file is absent.
- Commands: `midigenesis mgl compile PLAN --seed S --out F.mid --project F.mgproj`, and for the metrics
  `midigenesis_ws studio metrics batch --all --list LIST --out TABLE.tsv`.
- Known before the run: `rp629-repair-vs-fresh-2.md` (which engines use the seed; 5 of the 24 songs never change). The
  engines, plans and values below were chosen with that knowledge, and after reading how the compiler uses each field.

## RP-214: spread of the 12 metrics

Seeds 7101 to 7110. The metrics are the 12 of `specs/rp-214-seed-sensitivity/spec.md`. Per plan: sample SD over the seeds
that give a value (at least 5). Per group: median, P90 (nearest rank), largest, and the number of plans with SD 0. The
album plans and the 24 plans are never pooled. Beside them stands the recorded seed SD of E09 (`per-metric.json`,
sha256 `99ae630e6dd3bf4f...`, older build, 20 other seeds). It is a description without a pass value. It is void if two
exports of album-1 at seed 7101 differ; the export at seed 7102 must differ (planted).

## RP-606: field against seed

All 28 songs, seeds 7101 to 7110. The field is changed in the whole plan, everything else stays. "Engine part" means
every pitched track with an ENGINE; drums and written themes are not counted.

| Field | Values (small step, large step) | Read in the engine part | Expected |
| --- | --- | --- | --- |
| DENSITY of every engine part | 0.5 to 0.7, 0.5 to 0.9 | notes per bar | up |
| REGISTER, both ends moved | plan to +2, plan to +12 semitones | mean pitch | up |
| ENERGY of every section | 0.2 to 0.5, 0.2 to 0.8 | mean velocity | up |
| ENERGY a TO b (curve) | flat 0.5 to "0.2 TO 0.8" | mean velocity, second half of a section minus first half | up |
| TENSION of every section | 0.2 to 0.5, 0.2 to 0.8 (0.5 is the plan itself) | notes per bar, mean pitch, mean velocity | up |
| TENSION at DENSITY 0.7 | none to 0.8 | notes per bar | none stated |
| CADENCE AUTHENTIC in every harmony | none to stated | notes changed only | - |
| TEMPO x 1.25; METER 3/4 and 4/4 exchanged (6/8 to 3/4) | seeds 7101, 7102 | is the file as asked, are the notes the same | - |

- **Ratio** = change of the mean over 10 seeds, divided by the pooled SD between seeds of the two settings. At ratio 2, one
  seed on each side gives the right order in about 92% of tries (if values are normal).
- **No spread:** when the SD is 0 at both settings there is no ratio. These songs are counted apart with their raw change.
- **Rule:** a field "stands out from the seed" if the lower end of the exact 95% interval for the share of songs with ratio
  2 or more in the expected direction is at least 0.5, among songs with a spread. Songs are not independent (main-04/06 and
  main-07/09 are alike), so the intervals are somewhat too narrow.
- The same numbers are also read in section 2 only, because one section holds fewer notes. The step that would give ratio 2
  is worked out from the small step as if the line were straight.
- For every field: share of engine-part notes (track, start, length, pitch) that differ between the two outer values at the
  same seed, beside the same share between two seeds.
- TENSION 0.8 in section 2 only: does any note outside that section change, in any track? How a field scales depends on
  the steps I chose. Two fields must not be ranked by their ratios.

## RP-601: the order of two engines

In 14 tracks the ENGINE is replaced, everything else stays. Seeds 7101 to 7120 give the reference order (sign of the
mean difference, same seed for both engines). Seeds 7201 to 7220 are the tries.

| Group | Tracks | Engines (every pair) |
| --- | --- | --- |
| lead | main-04 SOLO_GTR, main-05 LEAD, main-07 SOLO, main-08 SOLO, main-20 LEAD | contour_arch, contour_wave, contour_descending |
| comp | main-03 KEYS, main-07 PIANO, main-19 KEYS | comp_comping, comp_block, comp_broken |
| arp | main-02 ARP, main-15 ARP, album-3 ARP | arp_evolving, arp_random, arp_updown |
| pad | main-13 PAD, main-14 PAD, main-17 CHORDS | pad_evolving_sparse, pad_voice_led |

36 pairs x 12 metrics = 432 cases. Each case is one of: *unknown* (a value is missing), *no difference* (0 at all 40
seeds), *fixed* (the same difference at all 40 seeds), *clear* (the 95% t interval of the 20 reference seeds excludes 0) or
*unclear* (it includes 0; "inconclusive" in the words of RP-601). Only clear and unclear cases can be wrong.

- **Main number:** share of cases in which seed 7201 alone gives the other order or a tie, with exact 95% interval, for
  clear cases and for clear plus unclear. Cases of one song hang together, so this interval is too narrow. Beside it: the
  share over all 20 tries, with an interval from redrawing whole songs (13 songs, 2,000 draws).
- **Seeds needed:** 200 random draws of k of the 20 tries; the smallest k from which on, up to 10, the mean has the
  reference order in 95% of draws. Above 10 the draws are nearly the same set, so the answer is then "more than 10".
- **Doubling:** does the order at seeds 7101 to 7110 stay with 7101 to 7120? Do the two separate sets of 20 agree?
- The reference is itself an estimate. For unclear cases "wrong" only means "not the same as the reference".

## Checks and planted failures (tried on made-up plans and numbers only; all came out as stated)

- The metric table gives the same mean and SD as `studio analyze --all --mgl --seeds`. A plan without a seed engine has one version.
- One note moved outside section 2 is found (1 lost, 1 new); an unchanged copy gives 0. A field that does nothing gives change 0.
  Exchanged labels give the wrong direction. Made-up numbers without an effect give ratio 2 or more in 0 of 1,000 tries,
  with an effect of 4 spreads in 999.
- Made-up engine pairs: no true difference gives about half wrong (0.47) and "more than 10"; a gap of 6 spreads gives 0
  wrong; tries turned round give all wrong.
- Second run in a new folder: RP-214 and RP-606 in full; RP-601 for the first engine of each track (14 of 39 versions).
  Any difference voids the result until it is explained.

## Changes from the older protocols

1. RP-214 (P3 in `rp-loop-b.md`): 40 compiles and 4 tables instead of 40 `studio analyze` calls; the values are the same (checked).
2. RP-606 (R4 in `rp-loop-e.md`): 28 songs and 10 seeds instead of 4 and 5; three values of TENSION instead of five; the field is
   changed in the whole plan; more fields; no rank correlation, since three values say little.
3. RP-601 (protocol 2 in `rp-loop-a.md`): pairs of engines instead of the two engine modes, as the brief of this group asks;
   20 tries that the reference does not use; the t interval instead of the RP-315 bound.

**Scripts** (work folder): `common.py` `26211b9a45adfe89c78db5d78a2e518f3f040bfaf8461c419fbbc6b698ba798b`, `fields.py`
`ec21a8ddad61ab5ddf0453475bfc794e32291bc2b592da0580ca16fcf69b47ec`, `spread.py`
`19811e0b068770e4ebb20d27724490e5e83916b059ca43e992e162525e095b11`, `plant606.py`
`62442791ec0ff35bbf11cfc56a5dac0661278fc061af9b0b4b43a47cb5e2220e`, `plant601.py`
`f4619528df80a6c41a03f0121ae4233ed42893ce6c627aab5b74a95772ef657e`.

## Results

Run 2026-12-22, 15:20 to 16:25 EST. No program failed and no plan was refused. **Second run:** all 476 files of RP-606, the 28
own-plan tables of RP-214 and the 28 repeated tables of RP-601 are the same. The two exports of album-1 at seed 7101 are the same;
seed 7102 differs. No rule was changed after a result.

### RP-214: the album plans change less with the seed than the 24 plans

| Metric | Album: plans with SD 0 (of 4) | Median | P90 | 24 plans: plans with SD 0 | Median | P90 | Root mean square | E09 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| harmony.chord_tone_ratio | 2 | 0.0002 | 0.0013 | 17 of 24 | 0 | 0.0014 | 0.0013 | 0.0014 |
| harmony.dissonance_rate | 0 | 0.0007 | 0.0012 | 16 of 24 | 0 | 0.0045 | 0.0026 | 0.0028 |
| harmony.voice_leading_smoothness | 4 | 0 | 0 | 10 of 14 | 0 | 0.0199 | 0.0078 | 0.0091 |
| melody.stepwise_ratio | 4 | 0 | 0 | 17 of 24 | 0 | 0.0265 | 0.0152 | 0.0153 |
| melody.interval_entropy | 4 | 0 | 0 | 17 of 24 | 0 | 0.0151 | 0.0081 | 0.0089 |
| melody.motif_recurrence | 4 | 0 | 0 | 17 of 24 | 0 | 0.0610 | 0.0290 | 0.0303 |
| rhythm.syncopation | 0 | 0.0009 | 0.0021 | 7 of 24 | 0.0024 | 0.0034 | 0.0030 | 0.0026 |
| rhythm.groove_consistency | 1 | 0.0046 | 0.0074 | 9 of 24 | 0.0125 | 0.0203 | 0.0142 | 0.0138 |
| arrangement.register_collisions | 4 | 0 | 0 | 16 of 24 | 0 | 0.0065 | 0.0032 | 0.0025 |
| arrangement.section_contrast | 1 | 0.0013 | 0.0026 | 7 of 24 | 0.0037 | 0.0106 | 0.0062 | 0.0060 |
| song.melody_chord_tone_time | 4 | 0 | 0 | 17 of 24 | 0 | 0.0124 | 0.0101 | 0.0103 |
| song.hook_recurrence | 4 (value 1.0) | 0 | 0 | 11 of 13 | 0 | 0.1176 | 0.0660 | 0.0616 |

- 7 of 12 metrics do not move at all in any album plan. The album tunes are written themes. All four album plans do change with
  the seed in other parts. The same 5 of the 24 plans as before (main-10, 12, 22, 23, 24) give the same notes at every seed.
- The root mean square over the 24 plans is close to E09's seed SD, with other seeds and a newer build.
- The largest median seed SD is 0.12 of the SD between the four album plans (groove_consistency); for the 24 plans 0.09.
- **Not done:** the songs of the MIDI lane, which the specification also names.

### RP-606: every measured field is far larger than the seed spread, on averages over a song

Median and range over the songs that have a spread. The last column counts songs with ratio 2 or more in the expected direction.

| Field, large step | Read | Raw change | Spread | Ratio | No spread (apart) | Ratio 2 or more |
| --- | --- | --- | --- | --- | --- | --- |
| DENSITY 0.5 to 0.9 | notes per bar | 4.29 | 0.06 | 86 (56 to 262) | 18 songs, 3.93 | 10/10 [0.69, 1.00] |
| REGISTER +12 | mean pitch | 12.0 | 0.06 | 193 (23 to 564) | 16 songs, 12.0 | 11/11 [0.72, 1.00] |
| ENERGY 0.2 to 0.8 | mean velocity | 23.9 | 0.17 | 148 (55 to 841) | 7 songs, 23.6 | 21/21 [0.84, 1.00] |
| ENERGY curve | rise in a section | 12.1 | 0.31 | 40 (17 to 124) | 7 songs, 12.0 | 21/21 [0.84, 1.00] |
| TENSION 0.2 to 0.8 | notes per bar | 3.81 | 0.09 | 52 (18 to 111) | 17 songs, 2.81 | 11/11 [0.72, 1.00] |
| TENSION 0.2 to 0.8 | mean pitch | 4.30 | 0.07 | 52 (16 to 153) | 0 songs | 28/28 [0.88, 1.00] |
| TENSION 0.2 to 0.8 | mean velocity | 15.4 | 0.16 | 92 (30 to 1,089) | 0 songs | 28/28 [0.88, 1.00] |

- **All five fields meet the rule on the whole song,** also with the small step (lowest ratio in the expected direction: 2.67, REGISTER
  +2). The ratios are large because an average over many notes hardly moves with the seed. The ratio is no measure of what a
  listener hears.
- One exception to the direction: in main-14, TENSION 0.2 to 0.5 lowers the mean pitch by 0.10; 0.2 to 0.8 raises it by 5.06.
- Read in section 2 only, every song with a spread has ratio 2 or more in the large step (lowest 3.06). For DENSITY and REGISTER (4 songs each) and
  TENSION on notes per bar (5 songs) that is too few to meet the rule: lower ends 0.40, 0.40 and 0.48.
- The smallest step that would give ratio 2, if the line is straight: at the median 0.01 to 0.02 for DENSITY, ENERGY and TENSION, and 0.09 of a
  semitone for REGISTER. Such values were not run; REGISTER takes only whole semitones.
- **Which notes are played is another matter.** Share of engine-part notes that differ, median over the songs with a seed effect:

| Field (songs) | Field changed, same seed | Seed changed, same field | Songs where the seed changes more |
| --- | --- | --- | --- |
| DENSITY 0.5 to 0.9 (13) | 0.28 | 0.20 | 2 |
| REGISTER +12 (12) | 1.00 | 0.09 | 0 |
| ENERGY, both forms (13) | 0 | 0.10 | 13 |
| TENSION 0.2 to 0.8 (28) | 0.67 | 0.39 | 2 |
| CADENCE AUTHENTIC (13) | 0.02 | 0.10 | 12 |

- ENERGY changes only loudness in the engine part, in all 28 songs. In 15 songs it also changes notes outside it (not planned; a drum rule in the source).
- TENSION away from 0.5 makes a fixed song depend on the seed: 0 of 28 songs keep the same notes at TENSION 0.2.
- CADENCE AUTHENTIC changes no engine-part note in 11 of 28 songs. In 3 of them compile warns "declared but not realised".
  In the other 8 it is silent; for the 3 of these that I tried, `mgl effects` says "no effect". This is flagged, not hidden.
- TENSION in section 2 only: notes outside the section changed in 0 of 280 songs. TENSION at DENSITY 0.7 does change the number of
  notes, in 25 of 28 songs. So the clause "leaves note count unchanged" is not met, by design (`src/mgl/compiler.cpp:831-832`).
- TEMPO is as asked in 56 of 56 songs, with the same notes in ticks. METER is as asked in 56 of 56, with other notes. Neither depends on the seed.

### RP-601: one seed gives the wrong order in about 1 of 10 clear cases, and in about 1 of 5 of all varying cases

432 cases: 27 unknown, 184 no difference, 7 fixed, 149 clear, 65 unclear (inconclusive). 60 of the 65 unclear cases are pairs of lead engines.

| Cases | Seed 7201 wrong or tied | All 20 tries (songs redrawn) | Right order with 1, 3, 5, 10 seeds | Seeds for 95% |
| --- | --- | --- | --- | --- |
| Clear | 17/149 = 0.11 [0.07, 0.18] | 0.10 [0.05, 0.14] | 0.90, 0.94, 0.95, 0.96 | 5 |
| Clear and unclear | 43/214 = 0.20 [0.15, 0.26] | 0.22 [0.14, 0.27] | 0.78, 0.82, 0.83, 0.83 | more than 10 |
| lead, clear | 11/81 [0.07, 0.23] | 0.16 [0.13, 0.19] | 0.84, 0.89, 0.91, 0.92 | more than 10 |
| comp, clear | 2/47 [0.01, 0.15] | 0.02 [0.01, 0.02] | 0.99, 1.00, 1.00, 1.00 | 1 |
| arp, clear | 4/9 [0.14, 0.79] | 0.10 [0.00, 0.23] | 0.91, 0.98, 0.99, 1.00 | 2 |
| pad, clear | 0/12 [0.00, 0.26] | 0.01 [0.00, 0.03] | 0.99, 1.00, 1.00, 1.00 | 1 |

- **"5 seeds" is an average.** Of the 149 clear cases, 92 need 1 seed, 36 need 2 to 5, 9 need 6 to 10 and 12 need more.
- **Doubling:** the order at 10 seeds stays at 20 in 149 of 149 clear and 60 of 65 unclear cases. This flatters, because the 20 contain the 10.
- **Two separate sets of 20 seeds agree** in 142 of 149 clear cases (0.95 [0.91, 0.98]) and in 35 of 65 unclear ones (0.54 [0.41, 0.66]), which is
  about chance. An unclear order should be reported as "inconclusive", not as an order.
- By metric (clear cases, all 20 tries): least stable are hook_recurrence (0.40, 4 cases), melody_chord_tone_time (0.27, 11) and
  motif_recurrence (0.25, 8). Most stable are voice_leading_smoothness (0, 3 cases) and stepwise_ratio (0.02, 15).
- These shares hold for these pairs, tracks and metrics. Pairs that are more alike would do worse. No order says that an engine is better.

## Papers

No sentence in `manuscript.md` or `technical-report.md` is contradicted. I searched both for seed, spread and field words; I did not read them
in full. One optional addition, `technical-report.md:671`. Old: "the MGL engines realise section TENSION (melody notes move toward tension or
stable chord tones)". Proposed addition: "a later build also changes the number and the height of the notes with TENSION".

## Not checked

- Other plans, one-section edits for fields other than TENSION, VARIATION, VOICING, engine parameters, and values between those listed.
- The two engine modes (default and boundary-aware) of the older RP-601 protocol, and the RP-315 bounds.
- The specification of RP-214 also asks for the MIDI-lane songs. RP-606 finding "score the key heard in the notes" was not touched.
- No new product fault was found. Script written after the results: `look.py` `8533b79825ad95694481e2bbc996e3bbb1b75e4fd6a76bbd03b68bb7270ce111`.
