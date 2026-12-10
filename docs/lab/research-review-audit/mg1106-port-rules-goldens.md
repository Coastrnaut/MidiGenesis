# MG-1106: port rules and golden cases for the independent baseline-metric port

Status: research case specification, 2026-12-09, research/paper worktree. Feature MG-1106 (Round 8, owner-approved
2026-12-09). Nothing was built, run or registered. No RC1 output was opened. Every value below is a hand computation on
a constructed fixture; a scratch script (standard library only, no product import) checked the arithmetic.

Inputs:
- the metrics and fixtures of [rev12-construct-checks.md](rev12-construct-checks.md) (cited as "rev12");
- the documented definitions: the metric cards `docs/lab/engineering/rounds/round6/metric-cards/<id>.md` (same text as
  `docs/lab/reference/metrics/metric-catalog.md`), the composite note in `docs/lab/reference/metrics/README.md`, the
  key procedure in `docs/lab/engineering/rounds/round6/contracts/theory-definitions.md` section 12 (cited as "TD 12"),
  the key-estimate contract `docs/lab/engineering/rounds/round6/contracts/key-estimate.md` and the adherence contract
  `docs/lab/engineering/rounds/round6/contracts/adherence.md`;
- the independence rules R1-R7 of `docs/lab/round8/oracle-independence.md` section 2;
- the tolerances of `docs/lab/paper/v2/reproduction-rules.md` section 2 and 2a.
- Format follows [s6-golden-cases.md](s6-golden-cases.md).

Research read the product code only to find where it departs from the documents (section 7). The port author must not
read it. Every port rule below is written from the documents; where they are silent, the rule is a research ruling and
is marked **(ruling)**.

## 0. Independence (R1-R7 for MG-1106)

- **R1.** Own target (suggested `mg_oracle_baseline`), standard library only, no product header, no product link.
  `governance.oracle_independence` must list it. A planted product include must fail.
- **R2.** Each metric has one practical method (a closed formula), so this is the "one method" case: the port is
  written from the documents listed above by an author who did not write `src/analysis`. Two separations are still
  required: the Pearson correlation is computed by the one-pass raw-sum form
  r = (Σxy - n·x̄·ȳ) / sqrt((Σx² - n·x̄²)(Σy² - n·ȳ²)), not the two-pass centred form; and the 4-gram count uses a
  sorted list, not a map. The different key method (another profile) is MG-1049's oracle, not this one.
- **R3.** The goldens below. Engineering pins each fixture by sha256 in its test.
- **R4.** No Python oracle exists for the baseline metrics. Two partial parities apply: `interval.gap_fill` against
  `tests/oracles/metric_family` (GF cases), and the key estimate against
  `scripts/experiments/theory_reference/theory_reference.py` `estimate_key` (profile kk, duration input) on the key
  cases with no Bass-role track (bass weight is a product parameter the reference does not have). Elsewhere R4 is "not
  applicable; R3 and the mutation log carry the weight".
- **R5.** The KK profile values are typed from the TD 12.1 table, never from `src/analysis/key_estimate.cpp`. The C_W
  weights have no external source: they are a product design choice, documented today only in code (and in a cookbook
  copy of the code). The port types them from section 5.2 of this file. That gap is a finding (section 7, D9).
- **R6.** Tolerances in section 1, fixed now, never widened after a failure.
- **R7.** Research reviews the MG-1106 spec against this file before implement, and confirms a sample of goldens by
  hand.

## 1. Shared rules

### 1.1 Port input (a composition view, no file reading)

The port reads a composition view, not a MIDI file: PPQ; metre map (bar index, numerator, denominator); declared key
(tonic pitch class, scale name); tracks (name, role, channel 1-16, notes); chord map entries (start tick, duration,
root pitch class, pitch-class set); sections (start bar, bars, planned energy); recorded motif ids. A note is
(track, pitch, onset, duration, velocity, motif id or "-"). "SMF variant" fixtures are given here directly as the view
the product's importer is expected to produce (one track, role from the GM program, no chord map, no sections, no
motifs, key C major, 4/4). The port never imports SMF itself; MG-1102's reader covers that.

Defaults for every fixture unless stated: PPQ 480, 4/4 throughout, declared key C major, velocity 80. One beat = 480
ticks, one bar = 1920. Bars are 0-based. Pitch 60 = C4. Tracks: "Lead" = role Lead, channel 1; "Piano" = role Piano,
channel 1; "Drums" = role Drums, channel 10.

### 1.2 Shared definitions

- **Pitched track.** Role is not Drums or Percussion, and channel is not 10. Source: the cards' relation row
  channel_remap ("reads the channel only to find drums (channel 10 or drum role)"). See D7.
- **Beat (ruling).** PPQ × 4 / denominator of the metre at bar 0. The cards do not define it. 4/4: 480; 6/8: 240.
- **Tick-in-bar.** Onset minus the start tick of the bar that holds it, under the metre map.
- **Bar start tick.** Sum of the bar lengths (numerator × beat of each bar) before it.
- **Section span.** [start tick of startBar, start tick of startBar + bars). A note is in a section by its onset only
  (half-open, as s6 R-R1) **(ruling)**.
- **Chord at tick t.** The chord-map entry with start ≤ t < start + duration. Fixtures never overlap entries; an
  overlapping map is out of scope.
- **Melody line (MG-617, from the cards).** All non-empty pitched tracks with role Lead, merged; else all non-empty
  pitched non-Bass tracks holding at least one motif-tagged note, merged; else the non-empty pitched track with the
  highest mean pitch (ties: first in track order). Then keep the highest pitch per onset, in onset order. Intervals
  iv[k] = pitch[k+1] - pitch[k].
- **Unknown.** A metric is unknown with a reason, or known with a value. Unknown is never 0. Reason text is not
  compared; the unknown flag is.
- **Clamp.** Every value is clamped to [0, 1] (card units "ratio 0..1").
- **Confidence** is not ported or compared.

### 1.3 Agreement rule with the product

| Value class | Rule | Source |
|---|---|---|
| Unknown flag, counts (hits, leaps, filled, grams, sections), key labels, tie sets, `defined`, verdicts | exact | reproduction-rules section 2, first row |
| Ratio metrics in [0, 1], C_F, C_W, coverage | 1e-9 absolute | section 2, ratios row |
| Pearson r of the key estimate (24 scores) | 1e-9 absolute | section 2, correlations row |
| longform.energy_arc_fit | 1e-7 absolute | section 2, "longform energy fits" row |

Section 2a: no metric here calls `erfc`, `exp`, `log` or `lgamma`, so its 4-ULP allowance does not apply. `sqrt` is
correctly rounded under IEEE 754. 2a's rule that every derived decision must be identical applies: unknown flags, key
labels, ties and verdicts must match exactly on every machine.

Both the port and the product must equal the golden (R3). Agreeing with each other is not enough. On a case marked
**DOC≠CODE**, the port must equal the doc value and the product is expected to give the stated product value. That
pair is recorded as `doc_code_disagreement` with both values. It is neither a port failure nor a product pass. Each
one goes to engineering as a finding with its case as the acceptance test.

## 2. C_F members

### 2.1 melody.leap_recovery

**Port rule** (card): on the melody line, a leap is |iv[k]| > 4. It is recovered when iv[k+1] exists, |iv[k+1]| ≤ 2
and iv[k+1] has the opposite sign. Value = recovered / leaps. With no leap: 1.0. Unknown when the line has fewer than
five notes. A leap on the last interval counts as a leap and cannot be recovered. No doc/code disagreement found.

Goldens (one Lead track, quarter notes, onsets 480·i, duration 480):

| Case | Pitches | Arithmetic | Expected | Planted wrong |
|---|---|---|---|---|
| LR-a | CT1 (2.3) | iv +4 +3 +2 -9 +2 +2 +3 0 +4 +3 -2 -1 +3 -7 -2. Leaps: -9 (next +2: opposite, ≤ 2: yes), -7 (next -2: same sign: no) | 1/2 = 0.5 | 1.0 (recovery by any step, sign ignored) |
| LR-b | 60 62 64 65 67 69 71 72 | iv 2 2 1 2 2 2 1; no leap | 1.0 | unknown (no-leap case treated as unknown) |
| LR-c | 60 69 74 62 64 | iv +9 +5 -12 +2. +9: next +5, \|5\| > 2: no. +5: next -12: no. -12: next +2: yes | 1/3 = 0.333333333333 | 0.5 (only the first two leaps counted) |
| LR-e | 60 62 64 65 72 | iv 2 2 1 7. One leap, on the last interval, no next interval | 0/1 = 0.0 | 1.0 (final leap dropped, so "no leap") |

Agreement: value 1e-9; unknown flag exact.

### 2.2 interval.gap_fill

**Port rule** (card): a qualifying leap is |iv[k]| ≥ 5 with at least one later interval. Let s = sign(iv[k]). For
m = k+1, k+2, k+3 (only while iv[m] exists), cum += -s · iv[m]. The leap is filled as soon as 2 · cum ≥ |iv[k]| after
any of these steps. Value = filled / qualifying leaps. Unknown when there is no qualifying leap.
Two readings are **rulings**, since the card says only "cumulative motion opposite to the leap ... reaches |iv[k]| / 2":
cum is net signed motion (a move in the leap's direction subtracts), and "reaches" is tested after each step, not
only after the third. The product agrees with both rulings (rev12 3.7).

Goldens (one Lead track, quarter notes):

| Case | Pitches | Arithmetic | Expected | Planted wrong |
|---|---|---|---|---|
| GF-a | 60 69 70 68 65 | iv +9 +1 -2 -3; s = +1; cum -1, 1, 4; 2·4 = 8 < 9 | 0/1 = 0.0 | 1.0 (contrary moves only: 2 + 3 = 5, 10 ≥ 9) |
| GF-b | 60 69 67 65 64 | iv +9 -2 -2 -1; cum 2, 4, 5; 2·5 = 10 ≥ 9 at step 3 | 1/1 = 1.0 | 0.0 (only two steps read) |
| GF-c | 60 69 66 64 68 | iv +9 -3 -2 +4; cum 3, 5, 1; 2·5 = 10 ≥ 9 at step 2 | 1/1 = 1.0 | 0.0 (tested only after the third step: 2·1 = 2) |
| GF-e | 60 62 64 65 72 | iv 2 2 1 7; the only leap is last, no later interval | unknown | 0.0 (unqualified leap counted) |

Agreement: value 1e-9; unknown flag exact. R4 parity: `tests/oracles/metric_family` must give the same four results.

### 2.3 harmony.chord_tone_ratio

**Port rule** (card): over pitched notes whose onset is a multiple of the beat (absolute tick, "start % beat == 0")
and that lie in a chord span at their onset: hits = those whose pitch class is in that chord's set. Value = hits /
counted notes. Unknown when there are no pitched notes, no chord map, or no counted note. No disagreement found.

Fixture **CT1**: one Lead track, 16 quarter notes, onset 480·i (i = 0..15), duration 480, pitches by bar
60 64 67 69 | 60 62 64 67 | 67 71 74 72 | 71 74 67 65. Chord map (0, 3840, root 0, {0,4,7}) and
(3840, 3840, root 7, {7,11,2}).

| Case | Change | Arithmetic | Expected | Planted wrong |
|---|---|---|---|---|
| CT1 | none | bar 1 (C): C E G yes, A no = 3; bar 2 (C): C yes, D no, E G yes = 3; bar 3 (G): G B D yes, C no = 3; bar 4 (G): B D G yes, F no = 3 | 12/16 = 0.75 | 0.8125 (13/16) |
| CT1-map | map = (0, 7680, root 5, {5,9,0}) | yes: 60, 69 / 60 / 72 / 65 → 2 + 1 + 1 + 1 | 5/16 = 0.3125 | 0.75 (map ignored) |
| CT1-off | each note becomes (pitch, 480·i, 240) plus (61, 480·i + 240, 240) | the 16 C#4 notes start off the beat and are not counted; the 16 on-beat notes are CT1's | 12/16 = 0.75 | 0.375 (C#4 counted: 12/32) |
| CT1-late | every onset +1 tick | no onset is a multiple of 480 | unknown | 0.0 |

Agreement: value 1e-9; hits and counted notes exact if exposed.

### 2.4 rhythm.accent_alignment

**Port rule** (card): over every note of every track, drums included. On-beat: tick-in-bar is a multiple of the beat.
Value = 0.5 + (mean on-beat velocity - mean off-beat velocity) / 64, clamped. If either group is empty: 0.5. Unknown
with fewer than four notes. No disagreement found.

| Case | Notes | Arithmetic | Expected | Planted wrong |
|---|---|---|---|---|
| A1 | Lead, i = 0..63: (60, 240·i, 240, 92 if i even else 68) | on 32 × 92, off 32 × 68; 0.5 + 24/64 | 0.875 | 0.5 (velocities ignored) |
| A2 | Lead, i = 0..63: (60, 240·i, 240, 80); Drums, j = 0..31: (36, 480·j, 240, 120) | on (32·80 + 32·120)/64 = 100; off 80; 0.5 + 20/64 | 0.8125 | 0.5 (drums excluded) |
| A3 | A1 with velocities 100 (even i) and 60 (odd i) | 0.5 + 40/64 = 1.125, clamped | 1.0 | 1.125 (no clamp) |
| A4 | A1's notes, metre 6/8 throughout | beat 240; every onset 240·i is a multiple of 240 in its bar; off group empty | 0.5 | 0.875 (beat fixed at a quarter) |

Agreement: value 1e-9.

## 3. C_W members (the 11 common weights)

### 3.1 harmony.scale_alignment

**Port rule** (card): duration of pitched notes whose pitch class is in the declared key's scale / duration of all
pitched notes. The scale is the declared key only; a later key change is not read. Unknown scale name: major. Unknown
with no pitched notes. Scale sets **(ruling, standard theory)**: major {0,2,4,5,7,9,11}, minor = natural minor
{0,2,3,5,7,8,10}, relative to the tonic. If the product's "minor" table differs, that is a finding.

| Case | Notes (Piano) | Key | Arithmetic | Expected | Planted wrong |
|---|---|---|---|---|---|
| SA-1 | (60, 0, 480), (66, 480, 240), (67, 720, 480) | C major | F# out: (480 + 480) / 1200 | 0.8 | 0.666666666667 (count 2/3, not duration) |
| SA-1G | SA-1 | G major | F# in G | 1.0 | 0.8 (key ignored) |
| SA-2 | 60 62 64 65 67 69 71 66, 480 each, consecutive | C major | F# out: 7 × 480 / 8 × 480 | 0.875 | 1.0 (key change at bar 2 read) |
| SA-min | 57 59 60 62 64 65 68, 480 each | A minor | G# (pc 8, degree 11 above A) out: 6/7 | 0.857142857143 | 1.0 (harmonic minor) |

Agreement: value 1e-9.

### 3.2 harmony.cadence_strength

**Port rule** (card): for each section, take the chord sounding at the section's last tick (span end - 1). Sections
with no chord there are left out. Value = sections whose chord root equals the key tonic / sections counted. Mode is
not read. Unknown with no chord map or no counted section. The metric reads no notes. No disagreement found.

Fixtures: key C major; sections S1 (bar 0, 4 bars) = [0, 7680) and S2 (bar 4, 4 bars) = [7680, 15360). Last ticks
7679 and 15359.

| Case | Chord map (start, duration, root, set) | Arithmetic | Expected | Planted wrong |
|---|---|---|---|---|
| CS-1 | (0, 5760, 0, {0,4,7}), (5760, 1920, 7, {7,11,2}), (7680, 5760, 5, {5,9,0}), (13440, 1920, 0, {0,4,7}) | S1 at 7679: G, no; S2 at 15359: C, yes | 1/2 = 0.5 | 1.0 |
| CS-2 | CS-1 with the last entry (13440, 1920, 0, {0,3,7}) (C minor) | root still 0 | 0.5 | 0.0 (mode read) |
| CS-gap | (0, 7680, 0, {0,4,7}), (7680, 3840, 5, {5,9,0}) | S1 at 7679: C, yes; S2 at 15359: no chord, left out | 1/1 = 1.0 | 0.5 (uncovered section in the denominator) |
| CS-none | no chord map | | unknown | 0.0 |

Agreement: value 1e-9; counts exact.

### 3.3 melody.motif_recurrence

**Port rule** (card): interval 4-grams of the melody line (iv[k..k+3], all k). Value = occurrences of grams that occur
more than once / all gram occurrences. Unknown when the line has fewer than five notes. No disagreement found.

| Case | Pitches (Lead, quarters) | Arithmetic | Expected | Planted wrong |
|---|---|---|---|---|
| MR-a | 60 62 64 65 67 69 71 72 | iv 2 2 1 2 2 2 1; grams (2,2,1,2) (2,1,2,2) (1,2,2,2) (2,2,2,1), all distinct | 0/4 = 0.0 | 0.25 (distinct grams / grams inverted) |
| MR-b | 60 × 32 | 31 zero intervals; 28 grams, all (0,0,0,0) | 28/28 = 1.0 | 0.0 (zero intervals skipped) |
| MR-d | 60 64 62 65 64 67 71 69 72 71 | iv +4 -2 +3 -1 +3 +4 -2 +3 -1; 6 grams; (4,-2,3,-1) at k = 0 and k = 5 | 2/6 = 0.333333333333 | 0.166666666667 (repeats counted once) |
| MR-short | 60 62 64 65 | 4 notes | unknown | 0.0 |

Agreement: value 1e-9; gram counts exact.

### 3.4 melody.stepwise_ratio

**Port rule** (card): count(1 ≤ |iv| ≤ 2) / count(iv ≠ 0) on the melody line. Unknown when the line has fewer than five
notes. **(ruling, doc over code)**: when every interval is 0 the card's formula is 0/0, so the port reports unknown with
reason `no_moving_interval`. **DOC≠CODE (D2)**: the product reports a known 0.0 (rev12 3.16).

| Case | Pitches (Lead, quarters) | Arithmetic | Expected | Planted wrong |
|---|---|---|---|---|
| ST-1 | 60 62 64 64 67 65 | iv 2 2 0 3 -2; steps 3; non-zero 4 | 3/4 = 0.75 | 0.6 (zero interval in the denominator: 3/5) |
| ST-rep | 60 × 8 | 7 zero intervals: 0/0 | port: unknown. Product: 0.0 (DOC≠CODE) | port 0.0 |
| ST-arp | 60 64 67 64 repeated 16 times (64 notes, eighths) | iv +4 +3 -3 -4 ...; 63 non-zero, 0 steps | 0/63 = 0.0 | unknown |
| ST-short | 60 62 64 65 | 4 notes | unknown | 1.0 |

Agreement: value 1e-9; on ST-rep the pair is logged as `doc_code_disagreement`.

### 3.5 rhythm.meter_coherence

**Port rule** (card): notes of all tracks whose tick-in-bar is a multiple of the beat / all notes. Unknown with fewer
than four notes. No disagreement found.

| Case | Notes (Lead, pitch 60) | Arithmetic | Expected | Planted wrong |
|---|---|---|---|---|
| MC-1 | i = 0..63: (240·i, 240) | 32 of 64 on a multiple of 480 | 0.5 | 1.0 (eighth grid taken as the beat) |
| MC-2 | MC-1, metre 6/8 | beat 240; all 64 on | 1.0 | 0.5 |
| MC-3 | i = 0..63: (240·i + 120, 240) | none on | 0.0 | 0.5 |
| MC-4 | j = 0..31: (480·j, 320) and (480·j + 320, 160) | swing: 32 of 64 on | 0.5 | 0.666666666667 |

Agreement: value 1e-9.

### 3.6 arrangement.role_separation

**Port rule** (card): for each non-empty pitched track, the median pitch. **(ruling, doc over code)**: "median" is the
usual median, so an even count takes the mean of the two middle values. Value = mean over track pairs of |median
difference| / 24, clamped. One pitched track: 1.0. Unknown with no pitched notes.
**DOC≠CODE (D1)**: the product takes the upper middle value for even counts (rev12 3.11). **DOC≠CODE (D7)**: the
product reads role only, so a non-drum role on channel 10 counts as pitched.

| Case | Tracks | Arithmetic | Expected | Planted wrong |
|---|---|---|---|---|
| RS-3 | one Piano track, any notes (use W-chord, 5.2) | single track | 1.0 | 0.0 |
| RS-4 | A (Piano, ch 1): (60, 0, 1920), (62, 1920, 1920); B (Lead, ch 2): (70, 0, 3840) | median A = (60 + 62)/2 = 61; \|61 - 70\| = 9; 9/24 | port 0.375. Product 0.333333333333 (upper median 62: 8/24, DOC≠CODE) | 0.416666666667 (lower median 60: 10/24) |
| RS-5 | Bass (role Bass, ch 2): (24, 0, 1920); Lead: (84, 0, 1920) | 60/24 = 2.5, clamped | 1.0 | 2.5 |
| RS-6 | A (Piano, ch 1): (60, 0, 1920); B (role Piano, ch 10): (72, 0, 1920) | B is not pitched (channel 10): one track | port 1.0. Product 0.5 (12/24, DOC≠CODE) | 0.5 |

Agreement: value 1e-9; RS-4 and RS-6 logged as `doc_code_disagreement`.

### 3.7 longform.energy_arc_fit

**Port rule** (card): x = planned energy per section, y = section density = notes of all tracks (drums included)
starting in the section / section bars (density as defined on the section_contrast card). Value = (r(x, y) + 1) / 2.
Unknown with fewer than three sections or no notes. **(ruling, doc over code)**: r is undefined when x or y has zero
variance, so the port reports unknown with reason `pearson_undefined`. **DOC≠CODE (D3)**: the product sets r = 0 and
reports a known 0.5. The same applies to every SMF import, whose planned energy defaults to 0.5 for each section
(rev12 3.12, EA-4).

Fixture **EA**: one Lead track, pitch 60. Sections S1 (bar 0, 4 bars), S2 (bar 4, 4 bars), S3 (bar 8, 4 bars).
Notes: S1 i = 0..15: (480·i, 480); S2 i = 0..31: (7680 + 240·i, 240); S3 i = 0..63: (15360 + 120·i, 120).
y = 16/4, 32/4, 64/4 = 4, 8, 16; ȳ = 28/3.

| Case | Energies | Arithmetic | Expected | Planted wrong |
|---|---|---|---|---|
| EA-1 | 0.2, 0.5, 0.8 | dx -0.3, 0, 0.3; dy -16/3, -4/3, 20/3; Σdxdy = 1.6 + 0 + 2.0 = 3.6; Σdx² = 0.18; Σdy² = 672/9 = 74.666667; r = 3.6 / sqrt(13.44) = 3.6 / 3.666060556 = 0.981980506062 | 0.990990253031 | 0.981980506062 (r not mapped) |
| EA-3 | 0.8, 0.5, 0.2 | r = -0.981980506062 | 0.009009746969 | 0.990990253031 (sign lost) |
| EA-2 | 0.5, 0.5, 0.5 | Σdx² = 0: r undefined | port: unknown. Product: 0.5 (DOC≠CODE) | port 0.5 |
| EA-two | S1 and S2 only (energies 0.2, 0.5) | two sections | unknown | 1.0 |

Agreement: value 1e-7 (reproduction-rules section 2, longform energy fits); EA-2 logged as `doc_code_disagreement`.

### 3.8 longform.theme_recurrence

**Port rule** (card, MG-615): for each recorded motif, count the sections holding at least one note tagged with it
(by onset). Value = the largest count / sections (ties: first recorded motif). Unknown with no motifs, no sections, or
no note tagged with a recorded motif. No disagreement found.

Fixtures: sections S1, S2, S3 as EA (no energy needed); one Lead track, duration 480 unless stated.

| Case | Motifs; notes (pitch, onset, motif) | Arithmetic | Expected | Planted wrong |
|---|---|---|---|---|
| TR-1 | [m1]; (60, 0, m1), (62, 7680, -), (64, 15360, m1) | m1 in S1, S3 | 2/3 = 0.666666666667 | 1.0 (a section counted by any note, tagged or not) |
| TR-2 | [m1, m2]; (60, 0, m1), (62, 480, m2), (64, 7680, m2), (65, 15360, m2), (67, 15840, m1) | m1: 2; m2: 3 | 3/3 = 1.0 | 0.666666666667 (first motif only) |
| TR-3 | [m1]; (60, 0, -), (62, 7680, -) | no tagged note | unknown | 0.0 |
| TR-4 | [m1]; (60, 7200, m1) with duration 960 | onset in S1; sounds into S2 but counts in S1 only | 1/3 = 0.333333333333 | 0.666666666667 (overlap rule) |

Agreement: value 1e-9.

### 3.9 longform.final_resolution

**Port rule** (card): 1 if the root of the last chord event equals the key tonic, else 0. Mode is not read. Unknown with
no chord map. **(ruling)**: "last" is the entry with the latest start tick. **Conditional DOC≠CODE (D8)**: the product
takes the last entry in stored order; the two agree whenever the map is stored in time order.

| Case | Chord map | Expected | Planted wrong |
|---|---|---|---|
| FR-1 | CS-1 | last root 0 = tonic: 1 | 0 |
| FR-2 | CS-1 with the last entry root 7 {7,11,2} | 0 | 1 |
| FR-3 | CS-2 (last chord C minor) | 1 (mode not read) | 0 |
| FR-4 (conditional) | CS-1's four entries stored in the order 13440, 0, 5760, 7680 | port 1 (latest start is C). Product 0 if it keeps stored order (last stored root 5). Drop the case if the fixture builder cannot store an unsorted map. | 0 for the port |

Agreement: exact (the value is 0 or 1).

### 3.10 expression.velocity_range

**Port rule** (card): v = the sorted velocities of pitched notes, n = their count. Value = (v[floor(95n/100)] -
v[floor(5n/100)]) / 127, with integer floor (do not compute 0.95·n in floating point). Unknown with fewer than four
pitched notes. No disagreement found.

| Case | Velocities (Piano, quarters, pitch 60) | Arithmetic | Expected | Planted wrong |
|---|---|---|---|---|
| VR-1 | 40, 44, ..., 116 (20 notes) | n = 20: v[1] = 44, v[19] = 116; 72/127 | 0.566929133858 | 0.598425196850 (min-max 76/127) |
| VR-2 | 19 × 80 and 1 × 127 | v[1] = 80, v[19] = 127; 47/127 | 0.370078740157 | 0.0 (upper index floor(95n/100) - 1) |
| VR-3 | 60, 70, 80, 90 | n = 4: floor(0.2) = 0, floor(3.8) = 3; 30/127 | 0.236220472441 | 0.157480314961 (upper index 2: (80 - 60)/127) |
| VR-4 | 60, 70, 80 | three notes | unknown | 0.157480314961 |

Agreement: value 1e-9.

## 4. Extra members for the default profile (progressive_trance)

E59 imports SMF with no preset, so C_W uses progressive_trance: the 11 common weights plus
rhythm.groove_consistency (2) and arrangement.section_contrast (1). The port needs both to reproduce C_W there.

**rhythm.groove_consistency** (card): per bar, the set of sixteenth positions floor(tick-in-bar / (beat/4)) that hold
an onset (all tracks). Value = mean Jaccard |A ∩ B| / |A ∪ B| over consecutive bar pairs, skipping pairs where both
bars are empty. Unknown with fewer than four notes or no counted pair. No disagreement found.
- GC-1: MC-1's notes (8 bars). Each bar {0, 2, ..., 14}; 7 pairs, each 1. Expected 1.0. Planted 0.875 (7/8, an
  eighth pair counted).
- GC-2: Lead (60, 0), (60, 480), (60, 960), (60, 1440), (60, 1920), (60, 2880), duration 240. Bar 0 {0,4,8,12}, bar 1
  {0,8}: 2/4. Expected 0.5. Planted 0.333333333333 (2/6, union counted with repeats).

**arrangement.section_contrast** (card): min(1, CV of section densities), density as 3.7. **(ruling)**: CV uses the
population standard deviation (divide by the number of sections). Unknown with fewer than two sections or no notes.
- SCt-1: EA's notes and sections. Densities 4, 8, 16; mean 28/3; population variance (672/9)/3 = 24.888889; SD
  4.988876516; CV 0.534522483825. Expected 0.534522483825. Planted 0.654653670708 (sample SD 6.110100927).
- SCt-2: EA with S1 only. Expected unknown. Planted 0.0.

Agreement: value 1e-9.

## 5. The two composites

### 5.1 C_F, the fitness composite (E09, E11)

**Port rule** (ranking rule text, "exclude: an unknown value is left out of its objective and counted, never imputed
as 0"; rev12 3.3): members melody.leap_recovery, interval.gap_fill, harmony.chord_tone_ratio, rhythm.accent_alignment,
weight 1 each, sense "more". C_F = mean of the known member values. With no known member, C_F is undefined. No
disagreement found (the product leaves its preference score empty then).

| Case | Fixture | Members | Expected | Planted wrong |
|---|---|---|---|---|
| F-rep | Lead i = 0..31: (60, 480·i, 480); chord map (0, 15360, 0, {0,4,7}) | leap 1.0 (no leap); gap unknown; chord 32/32 = 1.0; accent 0.5 (no off-beat note) | (1 + 1 + 0.5)/3 = 0.833333333333 | 0.625 (unknown as 0: 2.5/4) |
| F-CT1 | CT1 (2.3) | leap 0.5 (LR-a); gap: -9 filled at step 3 (cum 2, 4, 7; 14 ≥ 9), -7 not (cum -2, no more intervals): 1/2 = 0.5; chord 0.75; accent 0.5 | (0.5 + 0.5 + 0.75 + 0.5)/4 = 0.5625 | 0.583333333333 (gap_fill dropped) |
| F-none | one Piano track with no notes | all four unknown | undefined | 0.0 |

Agreement: value 1e-9; the set of known members exact.

### 5.2 C_W, the weight-profile composite (E10, E59)

**Port rule** (`docs/lab/reference/metrics/README.md`: "Unknown metrics are left out of the composite, never counted as
zero"; weights from rev12 3.4, see R5): C_W = Σ(w · v) / Σ(w over known members); coverage = Σ(w over known members) /
Σ(all w). Common weights: harmony.scale_alignment 2, harmony.chord_tone_ratio 2, harmony.cadence_strength 1,
melody.motif_recurrence 2, melody.stepwise_ratio 1, rhythm.meter_coherence 1, arrangement.role_separation 1,
longform.energy_arc_fit 2, longform.theme_recurrence 1, longform.final_resolution 1, expression.velocity_range 1
(sum 15). progressive_trance adds groove_consistency 2 and section_contrast 1 (sum 18). Its syncopation target has no
weight and is not used. Other profiles are out of scope. With no known member, C_W is undefined.
**DOC≠CODE (D4)**: then the product reports score 0.0 with coverage 0. Member disagreements D2 and D3 carry into C_W.

Fixtures (SMF-variant views, 1.1): one Piano track, 8 bars, progressive_trance. Unknown in both: chord_tone_ratio,
cadence_strength, energy_arc_fit, theme_recurrence, final_resolution (no chord map, sections or motifs) and
section_contrast.

| Case | Notes | Known members | Expected | Planted wrong |
|---|---|---|---|---|
| W-chord | j = 0..31: (60, 480·j, 480), (64, 480·j, 480), (67, 480·j, 480) | scale 1; motif 1 (line G4 × 32, 28 grams (0,0,0,0)); stepwise: port unknown (ST-rep rule), product 0.0; meter 96/96 = 1; role 1 (one track); velocity 0 (all 80); groove 1 ({0,4,8,12} each bar) | port: (2+2+1+1+0+2)/9 = 8/9 = 0.888888888889, coverage 9/18 = 0.5. Product: (2+2+0+1+1+0+2)/10 = 0.8, coverage 10/18 = 0.555555555556 (DOC≠CODE via D2) | 0.444444444444 (8/18: divided by all weight) |
| W-arp | i = 0..63: (60, 64, 67, 64 repeating by i mod 4, 240·i, 240) | scale 1; motif 1 (four rotating grams, 15 each of 60); stepwise 0/63 = 0; meter 32/64 = 0.5; role 1; velocity 0; groove 1 ({0,2,...,14} each bar) | (2 + 2 + 0 + 0.5 + 1 + 0 + 2)/10 = 0.75, coverage 10/18 = 0.555555555556, port and product | 0.416666666667 (7.5/18) |
| W-none | one Piano track with no notes | none | port: undefined, coverage 0. Product: 0.0 (DOC≠CODE, D4) | port 0.0 |

Agreement: value and coverage 1e-9; the set of known members exact.

## 6. Notes-only key estimate and key verdict

**Port rule, estimate** (TD 12; key-estimate contract, mode `notes_only`, profile `kk`, input `duration`, match
`pearson`): h[pc] = Σ duration × w over notes of pitched tracks, with w = 2.0 for Bass-role tracks and 1.0 otherwise
(the contract's documented `bass_weight` default; the plain procedure uses 1.0). The chord map and the declared key are
never read. For each of the 24 keys (tonic 0..11, major before minor), r = Pearson(h, profile rotated so index 0 sits
on the tonic). KK values from TD 12.1: major 6.35 2.23 3.48 2.33 4.38 4.09 2.52 5.19 2.39 3.66 2.29 2.88; minor 6.33
2.68 3.52 5.38 2.60 3.53 2.54 4.75 3.98 2.69 3.34 3.17. Ties (D7): every key within 1e-9 of the best r; the reported
key is the lowest tonic, major first; `tied` is true when more than one. Undefined (D7): Σh = 0 gives `empty`; all
twelve h equal and > 0 gives `flat_distribution`. Then key is null. "A key is never invented."

**Port rule, verdict** (adherence contract): target in the major family (major, ionian) or minor family (minor,
aeolian, harmonic_minor, melodic_minor): pass when the key is defined, the tonic is equal and the family is equal. Any
other mode: pass when the key is defined and the scale pitch-class set of the estimate equals the target mode's set.
**(ruling, doc over code)**: an undefined key gives verdict `not_estimable`, never pass or fail.
**DOC≠CODE (D5)**: the product verdict reads the legacy key, which is C major for undefined input, so a C major target
passes. **DOC≠CODE (D6)**: on ties the product verdict reads the legacy argmax; the contract itself lists the
augmented-triad case (key C major, legacy Ab major) as documented difference 3.

Hand formula for a 0/1 histogram with k ones: r = (Σ profile at those degrees - k·mean) / (sqrt(k - k²/12) · root),
where KK major mean 3.4825, root 4.375640 (centred sum of squares 19.146225), and KK minor mean 3.709167, root 4.000887
(16.007092). General h: r = (Σh·p - Σh·mean_p) / (sqrt(Σh² - (Σh)²/12) · root).

Fixtures: one Piano track unless stated, velocity 80.

| Case | Notes (pitch, onset, duration) | Arithmetic | Expected estimate | Verdict cases | Planted wrong |
|---|---|---|---|---|---|
| K1 | (60, 0, 1920), (64, 1920, 1920), (67, 3840, 1920) | k = 3, sqrt(2.25) = 1.5. C major degrees 0,4,7: 15.92 - 10.4475 = 5.4725 / 6.563460 = 0.833782800. E minor degrees 8,0,3: 15.69 - 11.1275 = 4.5625 / 6.001331 = 0.760248203 | C major, r 0.833782800; runner-up E minor 0.760248203; margin 0.073534597 | target C major: pass | E minor |
| K2 | 60 62 64 65 67 69 71, 480 each from 0 | k = 7, sqrt(7 - 49/12) = 1.707825. C major: 30.03 - 24.3775 = 5.6525 / 7.472831 = 0.756407093. A minor (degrees 0,2,3,5,7,8,10): 30.83 - 25.964167 = 4.865833 / 6.832815 = 0.712127265 | C major 0.756407093; runner-up A minor 0.712127265; G major 0.677454385 third | target A minor: fail (C major). Target D dorian: pass (set {0,2,4,5,7,9,11} equals C major's) | A minor |
| K12a | TD 12 worked example 12a: 60 62 64 65 67 69 71 at 480 each, then (72, 3360, 960) | h = C 3, D E F G A B 1 (units of 480) | C major 0.906066006; runner-up A minor 0.714212918 (TD 12a: 0.9061, 0.7142) | target C major: pass | margin 0 |
| K-tie | (60, 0, 1920), (64, 1920, 1920), (68, 3840, 1920) | C, E and Ab major all read degrees {0,4,8}: 6.35 + 4.38 + 2.39 = 13.12; 13.12 - 10.4475 = 2.6725 / 6.563460 = 0.407178535. Best minor: C# minor and F minor, degrees {11,3,7}: 13.30 - 11.1275 = 2.1725 / 6.001331 = 0.362003117 | key C major, tied true, tied keys [C major, E major, Ab major], r 0.407178535, runner-up E major, margin 0 | target C major: port pass; product verdict on the legacy key Ab major: fail (DOC≠CODE, D6) | tied false |
| K-bass | K1's Piano notes plus a Bass track (role Bass, ch 2): (45, 0, 1920) | h (units of 1920): C 1, E 1, G 1, A 2 (bass weight 2); Σh = 5, Σh² = 7, sqrt(7 - 25/12) = 2.217356. A minor (degrees 3,7,10,0): 5.38 + 4.75 + 3.34 + 2·6.33 = 26.13; 26.13 - 5·3.709167 = 7.584167 / 8.871391 = 0.854901875. C major: 6.35 + 4.38 + 5.19 + 2·3.66 = 23.24 - 17.4125 = 5.8275 / 9.702358 = 0.600627649 | A minor 0.854901875; runner-up C major 0.600627649. (At bass weight 1.0: C major 0.790719597 over A minor 0.759683792.) | target C major: fail | C major (bass weight 1.0) |
| K0 | one Drums track: (36, 480·j, 240), j = 0..7 | no pitched note: Σh = 0 | undefined, reason empty | target C major: port not_estimable; product pass (DOC≠CODE, D5) | C major |
| K-flat | 60, 61, ..., 71, 480 each, consecutive | all h = 480: zero variance | undefined, reason flat_distribution | target C major: port not_estimable; product pass (DOC≠CODE, D5) | C major |

Agreement: all 24 r values 1e-9; key label, tie set, `defined`, reason and verdict exact. R4 parity with
`theory_reference.py` (kk, duration) on K1, K2, K12a, K-tie, K0, K-flat (no Bass-role track there).

## 7. Gaming cases (rev12 section 5)

- **G-1 repeated single note against a varied melody (C_F).** F-rep 0.833333333333 > F-CT1 0.5625. Port and product
  agree. A repeated note outranks a melody under C_F, so E09 and E11 must call it the "fitness composite (4 metrics)",
  not a quality score.
- **G-2 struck chord against an arpeggio loop (C_W).** W-chord > W-arp under both rules: port 0.888888888889 vs 0.75;
  product 0.8 vs 0.75. The doc rule widens the gap, because the chord's stepwise 0/0 leaves the composite instead of
  pulling it down.
- **G-3 single-track role_separation.** RS-3 (one track) = 1.0, the maximum. Two tracks a major third apart, (60, 0,
  1920) and (64, 0, 1920) on separate pitched tracks, give 4/24 = 0.166666666667. Any one-track song beats every real
  arrangement under 2 octaves of mean spread. Port and product agree; the score is by design, and the card already says
  "1.0 with confidence 0.2 for a single track".

## 8. Planted-wrong-value log (mutation log)

Each run feeds one wrong value as the expected value, and once as the product's reported value. Both the port parity
check and the product parity check must reject it and name the metric and case. The table lists every case once.

| Case | Field | Right | Planted wrong | Error it models |
|---|---|---|---|---|
| LR-a | value | 0.5 | 1.0 | sign of the recovery ignored |
| LR-b | value | 1.0 | unknown | no-leap rule dropped |
| LR-c | value | 0.333333333333 | 0.5 | leaps undercounted |
| LR-e | value | 0.0 | 1.0 | final leap dropped |
| GF-a | value | 0.0 | 1.0 | contrary-only sum |
| GF-b | value | 1.0 | 0.0 | window of two intervals |
| GF-c | value | 1.0 | 0.0 | tested only after the third step |
| GF-e | unknown | unknown | 0.0 | leap with no continuation counted |
| CT1 | value | 0.75 | 0.8125 | off-by-one hit |
| CT1-map | value | 0.3125 | 0.75 | chord map ignored |
| CT1-off | value | 0.75 | 0.375 | off-beat notes counted |
| CT1-late | unknown | unknown | 0.0 | unknown imputed as 0 |
| A1 | value | 0.875 | 0.5 | velocity ignored |
| A2 | value | 0.8125 | 0.5 | drums excluded |
| A3 | value | 1.0 | 1.125 | no clamp |
| A4 | value | 0.5 | 0.875 | beat fixed at a quarter |
| SA-1 | value | 0.8 | 0.666666666667 | count instead of duration |
| SA-1G | value | 1.0 | 0.8 | declared key ignored |
| SA-2 | value | 0.875 | 1.0 | key change read |
| SA-min | value | 0.857142857143 | 1.0 | harmonic minor scale |
| CS-1 | value | 0.5 | 1.0 | chord at section start read |
| CS-2 | value | 0.5 | 0.0 | mode read |
| CS-gap | value | 1.0 | 0.5 | uncovered section counted |
| CS-none | unknown | unknown | 0.0 | unknown imputed as 0 |
| MR-a | value | 0.0 | 0.25 | distinct-gram share |
| MR-b | value | 1.0 | 0.0 | zero intervals skipped |
| MR-d | value | 0.333333333333 | 0.166666666667 | repeats counted once |
| MR-short | unknown | unknown | 0.0 | length rule dropped |
| ST-1 | value | 0.75 | 0.6 | zero interval in the denominator |
| ST-rep | unknown (port) | unknown | 0.0 | code value copied into the port |
| ST-arp | value | 0.0 | unknown | 0/63 read as undefined |
| ST-short | unknown | unknown | 1.0 | length rule dropped |
| MC-1 | value | 0.5 | 1.0 | eighth taken as the beat |
| MC-2 | value | 1.0 | 0.5 | metre ignored |
| MC-3 | value | 0.0 | 0.5 | onsets rounded to the grid |
| MC-4 | value | 0.5 | 0.666666666667 | durations read |
| RS-3 | value | 1.0 | 0.0 | single-track rule dropped |
| RS-4 | value (port) | 0.375 | 0.416666666667 | lower median |
| RS-5 | value | 1.0 | 2.5 | no clamp |
| RS-6 | value (port) | 1.0 | 0.5 | channel 10 read as pitched |
| EA-1 | value | 0.990990253031 | 0.981980506062 | r not mapped to [0, 1] |
| EA-3 | value | 0.009009746969 | 0.990990253031 | sign lost |
| EA-2 | unknown (port) | unknown | 0.5 | code value copied into the port |
| EA-two | unknown | unknown | 1.0 | section minimum dropped |
| TR-1 | value | 0.666666666667 | 1.0 | untagged notes counted |
| TR-2 | value | 1.0 | 0.666666666667 | first motif only |
| TR-3 | unknown | unknown | 0.0 | unknown imputed as 0 |
| TR-4 | value | 0.333333333333 | 0.666666666667 | membership by overlap |
| FR-1 | value | 1 | 0 | inverted |
| FR-2 | value | 0 | 1 | first chord read |
| FR-3 | value | 1 | 0 | mode read |
| FR-4 | value (port) | 1 | 0 | stored order (conditional case) |
| VR-1 | value | 0.566929133858 | 0.598425196850 | min-max range |
| VR-2 | value | 0.370078740157 | 0.0 | upper index off by one |
| VR-3 | value | 0.236220472441 | 0.157480314961 | upper index off by one |
| VR-4 | unknown | unknown | 0.157480314961 | length rule dropped |
| GC-1 | value | 1.0 | 0.875 | pair count off by one |
| GC-2 | value | 0.5 | 0.333333333333 | union with repeats |
| SCt-1 | value | 0.534522483825 | 0.654653670708 | sample SD |
| SCt-2 | unknown | unknown | 0.0 | section minimum dropped |
| F-rep | C_F | 0.833333333333 | 0.625 | unknown member as 0 |
| F-CT1 | C_F | 0.5625 | 0.583333333333 | member dropped |
| F-none | C_F | undefined | 0.0 | empty mean as 0 |
| W-chord | C_W (port) | 0.888888888889 | 0.444444444444 | divided by all weight |
| W-arp | C_W | 0.75 | 0.416666666667 | divided by all weight |
| W-none | C_W (port) | undefined | 0.0 | code value copied into the port |
| K1 | key | C major | E minor | argmax error |
| K2 | key | C major | A minor | relative minor confusion |
| K12a | margin | 0.191853088 | 0 | runner-up equal to key |
| K-tie | tied | true | false | float tie missed (no 1e-9 tolerance) |
| K-bass | key | A minor | C major | bass weight 1.0 used |
| K0 | key | undefined | C major | legacy key invented |
| K-flat | key | undefined | C major | legacy key invented |

K12a margin: 0.906066006 - 0.714212918 = 0.191853088.

## 9. Doc-versus-code disagreements (for engineering, as findings)

In every case below the port follows the document. Each case named is its acceptance test.

| Id | Metric | Document says | Product does | Case | Effect |
|---|---|---|---|---|---|
| D1 | arrangement.role_separation | "median pitch" | upper middle value for even counts | RS-4 (0.375 vs 0.333333) | small; any even-count track |
| D2 | melody.stepwise_ratio | formula count/count(iv ≠ 0), 0/0 when every interval is 0 | known 0.0 | ST-rep; carries into W-chord (C_W 0.888889 vs 0.8) | repeated-note lines |
| D3 | longform.energy_arc_fit | Pearson, undefined at zero variance | r = 0, known 0.5 | EA-2; every SMF import (flat default energy) | weight 2 in C_W; "no plan" scored as "half fit" |
| D4 | C_W | unknowns "never counted as zero" | 0.0 with coverage 0 when nothing is known | W-none | empty or unreadable songs score 0 instead of undefined |
| D5 | key verdict | TD 12.3 and the contract: undefined input gives key null; "a key is never invented" | verdict reads the legacy key, C major for undefined input, so a C major target passes | K0, K-flat | rev12 top risk 2; 8 RC1 primaries |
| D6 | key verdict | D7 ties: lowest tonic, major first; the contract says new checks read `key` | verdict reads the legacy argmax (contract difference 3: Ab major on the augmented triad) | K-tie | rare; ties only |
| D7 | pitched track (all members) | drums = channel 10 or a drum role | role only | RS-6 | native fixtures only; the SMF importer gives channel 10 the Drums role |
| D8 | longform.final_resolution | "last chord event" | last in stored order | FR-4 (conditional) | none when the map is time-ordered |
| D9 | C_W weights | no document outside code (and a cookbook copy of code) | weights live in code | all C_W cases | R5 cannot be met from a source; this file is the declared table |

No disagreement was found for leap_recovery, gap_fill (both rulings match the product), chord_tone_ratio,
accent_alignment, scale_alignment, cadence_strength, motif_recurrence, meter_coherence, theme_recurrence,
velocity_range, groove_consistency, section_contrast or C_F.

## 10. Corrections to rev12

- rev12 3.1 K1: "A minor r = 0.36200" is wrong. A minor reads degrees 3, 7, 10: 5.38 + 4.75 + 3.34 = 13.47;
  13.47 - 11.1275 = 2.3425 / 6.001331 = 0.390330. (0.36200 is the C# minor value of the augmented triad, K-tie.) The C
  major and E minor values, the margin and the argmax stand.
- rev12 3.4 W-chord: 0.80 is the product value. Under the documented stepwise rule (D2) the value is 8/9 = 0.888889 with
  coverage 0.5. The gaming conclusion stands and gets stronger.
- rev12 3.11 RS-4: 0.3333 is the product value; the documented median gives 0.375 (D1).
- rev12 3.12 EA-2 and EA-4: the known 0.5 is the product value; the documented formula gives unknown (D3).
- All other rev12 values used here were rechecked and hold.

## 11. Counts

- Metrics: 14 single metrics (the 4 C_F members and the 11 C_W members, harmony.chord_tone_ratio shared), 2 extra
  progressive_trance members, 2 composites, and the notes-only key estimate with its verdict: 19 items.
- Golden cases: 56 for the 14 metrics (4 each, FR-4 conditional), 4 for the 2 extra members, 6 for the composites, 7
  for the key (with 8 verdict checks): 73 cases, 73 mutation-log rows.
- Gaming cases: 3 (G-1, G-2, G-3), built from the goldens.
- Doc-versus-code disagreements: 9 (D1-D9). 10 goldens carry a DOC≠CODE pair: ST-rep, RS-4, RS-6, EA-2, FR-4
  (conditional), W-chord, W-none, K-tie, K0, K-flat.
