# MG-1106 amendment 001: second-pass rulings and the 6/8 chord_tone_ratio golden

Status: specify amendment, 2026-12-09, research/paper worktree. It amends the MG-1106 input of commit 3c4062bd6
([mg1106-port-rules-goldens.md](mg1106-port-rules-goldens.md)). That file is not edited in place. Nothing was built,
run or registered. No product or repo code was read or imported. The values below are hand computations on a
constructed fixture, checked with a scratch script (standard library only, run with `python -I`, kept outside the
repo).

## 1. Lead rulings carried into MG-1106 (commit 2150399d7)

The six research lead rulings of 2026-12-09 (about 19:50 EST) in
[goldens-second-pass.md](goldens-second-pass.md), section "Research lead rulings on the second pass", commit
2150399d7, are part of this amendment by reference. Their text there is authoritative; in short:

- **F1, LR-c.** The planted value 0.5 is relabelled "only the last two leaps counted". Value unchanged, still caught.
- **A1, S-6 G12b.** A locked track whose program changed contributes no tuples to O; D_lock = 4 (an S-6 ruling,
  listed here because the six rulings were issued together).
- **A2, S-6 G22.** Base B0, empty lock set, output equal to B0: P = 0/0 (undefined), D_lock = 0, E = 4 (S-6 ruling,
  listed for the same reason).
- **A3, key ties.** The runner-up is the next key in the D7 order; under a tie the margin is 0 and `tied = true`.
- **A4, groove_consistency.** Bars run from bar 0 to the bar holding the last onset; trailing empty bars not counted.
- **A5, chord_tone_ratio.** The rule stays as written (absolute tick). One golden in 6/8 is added where an
  absolute-tick chord lookup and a tick-in-bar chord lookup differ: case CT68 below.

## 2. New golden: CT68 (harmony.chord_tone_ratio in 6/8)

Port rule: unchanged from section 2.3 of the 3c4062bd6 file. A note is counted when it is pitched, its onset is a
multiple of the beat (absolute tick, "start % beat == 0") and the chord map has an entry at that onset; it is a hit
when its pitch class is in that entry's set. The chord is looked up at the **absolute onset tick** ("Chord at tick t",
section 1.2).

Beat: the beat ruling of section 1.2 (R7 in the brief): beat = PPQ × 4 / denominator of the metre at bar 0. Here
480 × 4 / 8 = 240. Bar length = 6 × 240 = 1440.

Fixture **CT68**: PPQ 480, metre map (bar 0, 6, 8) and no other entry (6/8 throughout), declared key C major, one
Lead track (role Lead, channel 1), velocity 80. Notes (pitch, onset, duration):

| Bar | Notes |
|---|---|
| 0 | (60, 0, 240), (61, 120, 120), (64, 240, 240), (67, 480, 240), (65, 720, 240), (69, 960, 240), (72, 1200, 240) |
| 1 | (71, 1440, 240), (62, 1560, 120), (74, 1680, 240), (67, 1920, 240), (64, 2160, 240), (67, 2400, 240), (65, 2640, 240) |

Chord map (start, duration, root, set), changing mid-bar in both bars:
(0, 720, root 0, {0,4,7}) C; (720, 720, root 5, {5,9,0}) F; (1440, 720, root 7, {7,11,2}) G;
(2160, 720, root 0, {0,4,7}) C.

Arithmetic under the stated rule (absolute tick):
- Counted notes: onsets 0, 240, 480, 720, 960, 1200, 1440, 1680, 1920, 2160, 2400, 2640 (12 notes). The two notes at
  120 and 1560 are off the beat (remainder 120) and are not counted.
- Bar 0: C chord at 0/240/480: C, E, G yes = 3; F chord at 720/960/1200: F, A, C yes = 3. Bar 0: 6.
- Bar 1: G chord at 1440/1680/1920: B, D, G yes = 3; C chord at 2160/2400/2640: E yes, G yes, F no = 2. Bar 1: 5.
- hits = 11, counted = 12, **value = 11/12 = 0.916666666667**.

Wrong reading (tick-in-bar chord lookup, chord found at onset mod 1440):
- Bar 0 is unchanged: 6.
- Bar 1 notes are looked up at 0, 240, 480 (C chord) and 720, 960, 1200 (F chord): B no, D no, G yes; E no, G no,
  F yes = 2.
- hits = 8, counted = 12, value 8/12 = **0.666666666667**. A port giving this value fails the case.

The on-beat filter is the same under both readings here: 1440 is a multiple of 240, so onset % 240 equals
(onset mod 1440) % 240 for every note. The case therefore isolates the chord lookup; it does not test the on-beat
filter of metres whose bar is not a whole number of beats.

| Case | Change | Arithmetic | Expected | Planted wrong |
|---|---|---|---|---|
| CT68 | 6/8 fixture above | 12 counted (off-beat 120 and 1560 dropped); hits 3 + 3 + 3 + 2 = 11 | 11/12 = 0.916666666667 | 1.0 (beat taken as 480 regardless of the denominator: onsets 0, 480, 960, 1440, 1920, 2400 counted, all 6 hit) |

Tick-in-bar lookup value (recorded beside the case, not a separate case): 0.666666666667 (8/12).

Agreement: value 1e-9 absolute; hits (11) and counted notes (12) exact if exposed. The expected value differs from
both the tick-in-bar value (gap 0.25) and the planted value (gap 0.083333333333) beyond the tolerance. Mutation log
entry for the port's test: CT68, value, 0.916666666667, planted 1.0, "beat ignores metre denominator"; and CT68,
value, 0.916666666667, 0.666666666667, "chord looked up at tick-in-bar".

Engineering pins the CT68 fixture by sha256 in its test (R3), as for the other cases.
