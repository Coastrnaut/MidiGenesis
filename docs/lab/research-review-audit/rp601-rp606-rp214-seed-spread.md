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
