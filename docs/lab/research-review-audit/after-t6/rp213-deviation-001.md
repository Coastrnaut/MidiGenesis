# RP-213 deviation note 001 (2026-12-10, before any case ran)

Protocol: `rp213-metamorphic-residue.md`, fixed at b1e5f72cf. Review answered:
`review-rp213-217.md` (non-writer methods review, findings 213-1..213-10).

Written 2026-12-10 ~21:00 EST by a research writer agent, outcome blind: no run folder, cells file,
MidiGenesis-out content, lane log, rulings file or holdout path was read, and no case of RP-213 has run. The protocol
file is not edited. This note is its dated deviation note 001 under the protocol's own rule; every rule below holds from
the first case on. Where this note and section 3 or 4 of the protocol differ, this note governs.

Read for this note (product source, read only): `src/analysis/metric_relations_data.cpp` (the MG-712 relation
declaration table: what each metric reads), `src/analysis/metric_registry.cpp` (metric formulas), `src/cli/` command
examples (the `studio export --format mid` form and the global `--seed` option), and the SECTION and TRACK lines of the
four album fixtures.

## D1. Generator for the 200 generated cases (213-1, blocker): fixed, with a narrower claim

**Recipe.** Generated case i, for i = 1..200:

- plan = fixture F((i - 1) mod 4 + 1), so F1 takes cases 1, 5, 9, ..., F4 takes cases 4, 8, 12, ...; each fixture
  gets 50 cases;
- seed s(i) = 7004000 + i (seeds 7004001..7004200; no overlap with the planted seeds 7001-7003 or with RP-214, 215
  and 216 seeds);
- the case song = `studio export --input <plan>.mgl --format mid --seed <s(i)> --out <dir> --json` on the run binary,
  no other option. If the run binary refuses this form, no case runs until a dated deviation note names the form.

One generated case is one song. It is transformed once per relation and scored by every component of every
applicable class; it is not drawn again per class.

**Relation-specific inputs for generated cases.**

| Relation | Generated case input |
|---|---|
| R01-R07, R11 | the case song, transformed as in section 3 |
| R08 | export, re-import, export again, starting from the case song |
| R09 | region bars 9-12 on BASS of the case song, regeneration seed s(i), every LEAD_* track locked (every fixture has BASS in every section and themed LEAD_* tracks) |
| R10 | the plan compiled at s(i) and at 7004500 + i; compare the LEAD_* tracks (written THEME lines; no new THEME text is written) |
| R12 | the plan reformatted by `mgl format`, plus the fixed comment line `// RP-213 R12` (the fixtures' own comment form) after the first line, compiled at s(i); compared with the unformatted plan compiled at s(i) |

**Detectable-rate claim, narrowed.** The 200 cases come from 4 hand-written plans, so cases from one plan are not
independent draws from the product's songs. The report states, per applicable relation x class pair with 0
violations: "0 violations in 200 generated cases (4 fixture plans x 50 seeds; planted cases not counted): 95% one-sided
upper bound 3/200 = 0.015 for this case population, assuming independent cases, which holds only approximately because
the cases share four plans". It also gives the per-plan bound 3/50 = 0.06. No sentence extends the bound to plans other
than F1-F4.

**Run size.** 200 case songs; 12 x 200 = 2,400 transformed songs; with the 77 applicable relation x class cells of D4,
77 x 200 = 15,400 case x cell evaluations, plus 77 x 12 = 924 planted evaluations and the controls of D2.

## D2. Violating controls per class (213-2, major): fixed

The control of section 3 is one change per relation, so it cannot reach every class. From now on each relation x class
pair has its own **class control**: the pair's planted pass input with the class perturbation below applied after the
transform. A pair is void only when its class control is not flagged. "Target track" = the first non-drum track in
file order with at least 8 notes in the song.

| Class | Class perturbation (applied to the transformed song) |
|---|---|
| pitch, interval, harmony, song, analyzers | every second note of the target track in onset order (ties: lower pitch first) +1 semitone (127 stays 127 and is counted) |
| rhythm | every second note of the target track: onset + one sixteenth (ticks per quarter / 4) |
| dynamics | every second note of the target track: velocity v becomes v + 32 when v <= 95, else v - 32 |
| structure | the first bar of the second section moves one bar later (the first section gains a bar, the second loses one) in the section map the component reads: plan SECTION lines for compiled songs, marker events for imported SMF |
| arrangement | every note of the target track inside the second section deleted |
| seam | every note of the target track in the last bar before each section boundary +1 semitone |
| engines | for R09 and R10 the relation's own control of section 3; for R07 and R12 the pitch perturbation on the first engine-driven track |
| export / SMF reader | the relation's own control for R08; for R02, R03, R04, R07 and R12 one note of the target track shortened by 1 tick |

The original control of section 3 is still run once per pair and reported in its own column: "original control
flagged" or "original control does not touch this class". That column never voids a pair. The report's void column
counts only class controls that were missed ("void: class control missed").

## D3. NC1 (213-3, major): fixed

- **Remap (replaces "random, seeded")**: every non-drum note pitch p becomes (37 x p + 11) mod 128. Because 37 and 128
  share no factor, this is a one-to-one map of 0..127, and it is not a pitch-class permutation. Worked values: 60 -> 55,
  62 -> 1, 64 -> 75, 65 -> 112, 67 -> 58 (so the step C4-D4 becomes a jump of 54 semitones). The map needs no random
  number generator and is the same on every platform.
- **Named components**: `melody.stepwise_ratio`, `melody.interval_entropy`, `melody.leap_recovery` (all three are in
  the product catalog).
- **Rule**: NC1 is applied to F1 compiled at seed 7001 and declared INV. NC1 passes when at least one named component
  is flagged (its value differs beyond the tolerance of D7). If none is flagged, the whole run is void.
- NC1 is a run control only; it is not a row of the class table.

## D4. Per-component expectations and new classes (213-4, major): fixed

**Precedence** (written beside each component in the enumeration commit, before the first case):

1. the row text of section 3 (and this note);
2. for metrics, the MG-712 relation declaration table (`src/analysis/metric_relations_data.cpp` at the run binary's
   source commit, cited by its sha256 in the enumeration commit), where one of its columns matches the relation (see
   below);
3. the class table of section 4, extended below, only where 1 and 2 are silent.

**Resolved conflicts.**

- R01: a metric is INV only when its velocity_scale cell in the MG-712 table is an invariant reason with tolerance
  1e-9 (`vel0`, `mg287_vel`); every other cell (for example `mg287_vel_acc`, `v_range`, `v_corr`, `v_energy`) is NA.
  Analyzers that read velocity (accent, groove, dynamics) are NA; the enumeration commit lists them.
- R05: harmony metrics NA (inversion turns major chords minor). Interval and pitch metrics are INV only when their
  MG-712 transpose cell is `relpitch` or `pchist`; `keyrel`, `chordq`, `fifths` and `octband_t` are NA.
- R06: `melody.leap_recovery` NA (leap-then-step becomes step-then-leap). Generally under R06 a component is INV only
  when its value depends on the multiset of pitches or of interval sizes alone; every order-reading component is NA.
- R10: INV applies to the notes of the themed LEAD_* tracks only; engine-driven tracks are NA (the row text governs;
  the table's "engines INV" means the themed-track output).

**New classes** (added to the class table of section 4):

| Class | R01 | R02 | R03 | R04 | R05 | R06 | R07 | R08 | R09 | R10 | R11 | R12 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| harmony metrics | INV | INV | INV | INV | NA | NA | INV | NA | NA | NA | EQV(map, D5) | INV |
| arrangement metrics | INV | INV | INV | NA | NA | NA | INV | NA | NA | NA | NA | INV |
| song metrics | INV | INV | INV | NA | NA | NA | INV | NA | NA | NA | NA | INV |
| seam metrics | INV | INV | INV | NA | NA | NA | INV | NA | NA | NA | NA | INV |

Arrangement, song and seam metrics are NA under R04 because they read track roles (melody, bass) or section notes by
track (D6). Cells: 55 from the original table + 7 + 5 + 5 + 5 = **77** applicable relation x class cells.

## D5. R11 exact map (213-5, major): fixed, with a correction to the review's formula

The tolerance "stated per metric at enumeration" is withdrawn. R11 becomes EQV(map) with the map fixed now:

- the expected value = the component's own registered formula (its `metric_registry` text, quoted in the enumeration
  commit) applied to the original song's per-bar inputs x_1..x_B with the last section's per-bar inputs
  x_(B-b+1)..x_B appended once;
- for a component whose value is the plain mean of per-bar values this is the review's (B x a + b x a_last) / (B + b);
- for a pooled ratio over notes (C chord-tone notes of N notes) it is (C + c_last) / (N + n_last), with c_last and
  n_last the component's own counts on the last section;
- `rhythm.density_consistency` is not a mean: its registered formula is 1 - min(1, coefficient of variation of the
  onsets per bar). Worked example: onsets per bar 8, 8, 16, 16 with a 2-bar last section give 8, 8, 16, 16, 16, 16
  after duplication; with the population standard deviation the value moves from 0.666667 to 0.717157, with the sample
  standard deviation from 0.615100 to 0.690161. The enumeration commit quotes which one the registry formula uses;
- a component whose per-bar inputs or counts cannot be read from its own output is NA for R11 ("map not computable",
  counted), never given a looser bound.

A difference from the map beyond the tolerance of D7 is a violation. Totals stay NA.

## D6. R04 format 0 (213-6, major): fixed

Under R04 a component is INV only when it reads notes and channels alone. Every component that reads track names,
track count, track order or roles (including role-based melody or bass detection) is NA for R04, listed by name in the
enumeration commit before the first case. No R04 difference on a listed NA component is reported as a violation or
explained after the run.

## D7. Minor fixes (213-7 .. 213-10): fixed

- **213-7**: the component list is read from the run binary itself (named by its sha256 in the scoped brief). The
  enumeration commit records that sha256 and the command that listed the catalog. "The release-candidate sha" in
  section 4 means this binary.
- **213-8**: two numbers are equal when abs(a - b) <= 1e-9 x max(1, abs(a)), with a the value on the untransformed
  song (absolute 1e-9 below 1, relative 1e-9 above 1).
- **213-9**: the wording of D1 replaces "stated as the detectable rate": 95% one-sided, planted cases not counted,
  independence approximate.
- **213-10**: R05 tonic t = the key tonic's pitch class + 60. A pitch outside 0..127 after inversion moves by 12 until
  inside; a case with any moved note is "out of range" for R05 (counted, not a violation, not a pass). R06 = full time
  mirror of the whole song: a note at onset t with duration d moves to E - t - d, where E is the end tick of the song's
  last note; every track, drums included.

## Report additions

The report table gains the columns "Class control flagged", "Original control flagged or does not touch", "Out of
range (R05)" and "Map not computable (R11)", and the failure list names the class control used.

## Disposition table

| Finding | Severity | Disposition |
|---|---|---|
| 213-1 | blocker | fixed (D1: recipe, seed rule, narrowed rate claim) |
| 213-2 | major | fixed (D2: class controls; original control reported apart) |
| 213-3 | major | fixed (D3: fixed one-to-one remap, named set, pass rule) |
| 213-4 | major | fixed (D4: precedence, resolved conflicts, four new classes, 77 cells) |
| 213-5 | major | fixed (D5: exact map; the review's mean formula corrected for non-mean metrics) |
| 213-6 | major | fixed (D6: notes-and-channels only, listed NA) |
| 213-7 | minor | fixed (D7) |
| 213-8 | minor | fixed (D7) |
| 213-9 | minor | fixed (D1, D7) |
| 213-10 | minor | fixed (D7) |

Counts: 10 findings; fixed 10, deferred 0, rejected 0.
