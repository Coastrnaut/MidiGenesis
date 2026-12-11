# Methods review of the after-T6 protocols RP-213..RP-217 (before any run)

Reviewed 2026-12-10 (EST) by a non-writer reviewer, outcome blind. Subject: the protocols fixed at b1e5f72cf:
`rp213-metamorphic-residue.md`, `rp214-seed-sensitivity.md`, `rp215-declared-realised-structure.md` with
`rp215-scope.tsv`, `rp216-context-aware-regeneration.md`, `rp217-n1-n3-n5.md`, and `specs/rp-213..217-*/`.

What was read: the five protocols, the scope file, the FR/SC lines of the five spec.md files, the four album fixtures
(`tests/fixtures/album/01..04*.mgl`, SECTION and TRACK lines, to check region and track claims), the N1/N3/N5 source
text (`steer12-new-idea-proposals.md` l.21-75, 135-178, 221-306), and the product metric names in `src/` (all 17
metric names the protocols use exist). Not read: rulings, cells files, MidiGenesis-out, lane logs, run output,
holdout paths. Nothing was built or run.

**How to apply the fixes.** Each protocol says its fixed part was fixed at its commit (b1e5f72cf). No case has run, so
every fix below can go in as a dated deviation note ("before any case") without touching the original text. That keeps
the record honest and the fixes outcome blind. Do them before the first case of each protocol.

Severity: **blocker** = the primary result cannot be computed without a choice made later; **major** = a forking path
or a control that cannot do its job; **minor** = wording or a gap that a careful runner would fill the same way.

## Summary

| Protocol | Blocker | Major | Minor |
|---|---|---|---|
| RP-213 metamorphic residue | 1 | 5 | 4 |
| RP-214 seed sensitivity | 0 | 1 | 4 |
| RP-215 declared vs realised structure | 0 | 1 | 5 |
| RP-216 context-aware regeneration | 0 | 4 | 3 |
| RP-217 N1/N3/N5 | 1 | 6 | 5 |
| **Total** | **2** | **17** | **21** |

Checks that passed everywhere: no input touches the holdout; RP-213, 214, 215 and 216 use no RC1 record (RP-217's N3
and N5 use RC1 records by design and label them); strata are never pooled; every protocol has a dated-deviation rule;
no reader-typed regex anywhere; plain English throughout. Arithmetic rechecked and correct: RP-213 rule of three
3/200 = 0.015; RP-215 planted energies 3.15, 8.06, 20.16, 30.24 and 12.09 (CHORUS in T-fail: 256 note-ons over 12
bars = 21.33 per bar, note-weighted mean velocity 72, 21.33 x 72 / 127 = 12.09), hit rates 3/3 and 2/3, rho +1 and -1;
RP-216 24 regions x 5 seeds = 120 pairs, planted joins 11 and 11 semitones; all 12 RP-216 regions sit where the
protocol says in the fixtures.

## RP-213 Metamorphic residue

| # | Sev | Finding | Fix |
|---|---|---|---|
| 213-1 | blocker | The "200 seeded generated cases per relation and component class" (the bulk of the run and the only basis of the 0.015 detectable rate) have no generator: what is generated (plans? SMF files? from which template, which engines, which lengths), how 200 seeds come from "generator seed 7004", and whether R09/R10 cases need written THEME leads, are all left open. Whoever writes the generator after T6 picks the case population. | Deviation note before any case: name the generator (an existing `studio` command or a fixed recipe), its template, and the seed rule (for example seeds 7004001..7004200), and state that one generated case is one song scored by every component of the class. If no generator can be fixed, drop the 200 and the detectable-rate claim and report the 12 planted cases only. |
| 213-2 | major | Violating controls are one fixed change per relation, not per class, so many cannot be flagged by the class under test and will make the pair void by design: R01 (one pitch +1) is invisible to rhythm and dynamics metrics; R02 (one note +1 tick) is invisible to pitch metrics; R03 (tempo meta doubled) is invisible to every metric counted in beats; R11 (copy transposed +7) is invisible to `rhythm.density_consistency`, the row's own example. The void count will then reflect control design, not the product. | Give each relation one control per class that changes what that class reads (pitch class: one pitch +1; rhythm class: one onset +1/16; dynamics: one velocity x2; structure: one section boundary moved one bar), fixed in the deviation note. Report "void because the control does not touch this class" apart from "void because a sensitive control was missed". |
| 213-3 | major | NC1 ("random pitch remap, declared INV, pitch-order metrics") names a class that is not in the class table, and "if NC1 is not flagged, the whole run is void" does not say flagged by which component (any? all? a named one?). A seeded pitch-class permutation also leaves pitch-histogram entropy unchanged, so some pitch metrics correctly stay equal. | Name the NC1 component set (for example `melody.stepwise_ratio`, `melody.interval_entropy`, `melody.leap_recovery`) and the rule "NC1 passes when at least one named component is flagged on F1 seed 7001; otherwise the run is void". Fix the remap (a seeded random map of each MIDI pitch to a pitch within 0..127, not a pitch-class permutation). |
| 213-4 | major | The class table assigns no class to harmony.*, arrangement.*, song.* or seam.* metrics, and its cells contradict the row text: R06 row says contour/phrase metrics NA but the table gives all interval metrics INV (`melody.leap_recovery` is not retrograde-invariant: leap-then-step becomes step-then-leap); R05 inversion turns major chords minor, so harmony metrics cannot be INV; R10 table says engines INV while the row says engine tracks NA; R01 gives analyzers INV though accent or groove analyzers read velocity. Which governs is not stated, so expectations can be read after the fact. | State "the per-component expectation is written beside each component in the enumeration commit, from the row text; the class table is the default only where the row text is silent". Add harmony, arrangement, song and seam classes with their 12 expectations; set R05 harmony NA, R06 `melody.leap_recovery` NA, R01 velocity-reading analyzers NA. |
| 213-5 | major | R11's tolerance ("bound stated per metric at enumeration") is a measure chosen later, inside a commit the protocol says "is not an edit". | Replace the bound with an exact map fixed now: the expected per-bar average after duplication is (B x a + b x a_last) / (B + b), with B the song's bars, a the original average, b and a_last the last section's bars and average; flag any difference over 1e-9. R11 becomes EQV(map). |
| 213-6 | major | R04 expects format 0 import to be INV for pitch, interval and analyzer components, but format 0 merges tracks and drops track names and roles, so any role- or track-based component will differ by construction; the resulting "violations" would then be explained away after the run. | Restrict R04's INV to components that read only notes and channels, mark track- or role-based components NA before the run (list them in the enumeration commit), or move them to a separate EQV row "differs only by lost track identity". |
| 213-7 | minor | "the run binary's catalog at the release-candidate sha" does not say which candidate (RC1 or rc.2), while the binary is named only by a later brief. | Enumerate from the catalog of the exact run binary (named by sha256), and record that sha256 in the enumeration commit. |
| 213-8 | minor | "Numbers equal within 1e-9" does not say absolute or relative. | Absolute 1e-9 on the metric's own scale, or relative 1e-9 for values over 1; pick one in the note. |
| 213-9 | minor | The rule-of-three bound is a 95% one-sided bound and assumes independent cases; whether the 12 planted cases are in n is not said. | Write "0 violations in 200 generated cases: 95% upper bound 0.015 (planted cases not counted)". |
| 213-10 | minor | R05 inversion can push pitches outside 0..127 and R06 "reverse note order in time" can mean pitch retrograde (rhythm kept) or a full time mirror. | Fix: out-of-range pitches move by octaves into range (counted); R06 = full time mirror (onset t becomes song end - t - duration). |

Run size for planning (from the class table as written): 55 applicable relation x class cells; with 200 generated
cases each that is 11,000 generated cases plus 12 planted per pair.

## RP-214 Seed sensitivity

| # | Sev | Finding | Fix |
|---|---|---|---|
| 214-1 | major | "Every option stays fixed within a stratum" but the compile command and its options are not named; the option set (for example any refinement or humanize setting) changes the spread being estimated and could be chosen after T6. | Deviation note: the exact command per stratum (the plain compile command with only `--seed` varying, every other option at its default), recorded in the run log. |
| 214-2 | minor | The determinism plan ("one plan per stratum") is not named. | The first plan in id order (D1; for MF and MO the first index row with a kept plan). |
| 214-3 | minor | Median of an even count is undefined; with 4 dev plans the nearest-rank P90 is position ceil(3.6) = 4, the maximum. | Median of an even count = mean of the two middle values; note that P90 of 4 plans is the maximum. |
| 214-4 | minor | The report columns "Too few", "Undefined", "Failures" mix units (plans vs seed runs). | Too few = plans; Undefined and Failures = seed runs. |
| 214-5 | minor | "the MIDI lane's index (at its committed sha)" does not say which commit if the index is committed more than once. | The index at the commit named in the MIDI-lane close record. |

## RP-215 Declared vs realised structure

| # | Sev | Finding | Fix |
|---|---|---|---|
| 215-1 | major | Both planted cases are clean step changes, so nothing tests how the boundary rule treats ordinary within-section change (a fill bar). On real songs M1 may fail almost everywhere for that reason, inviting a rule change after the run. | Add before any scope row a planted case T-fill = T-pass with bar 8 at 24 onsets (velocity 64, same tracks). Expected: realised boundary at 8 (24 vs 16: difference 8 >= 7.2), bar 9 dropped by the window rule, 5 segments, so M1 fail; M2 pass; M3 3/3 pass; M4 rho 1.0 pass (VERSE energy 17 x 64 / 127 = 8.57). This records M1's sensitivity before the data. |
| 215-2 | minor | "Consecutive boundary bars inside a 2-bar window keep the first" can mean boundaries 1 apart or up to 2 apart. | "A boundary within 1 bar after a kept boundary is dropped" (matches the T-fill figures above). |
| 215-3 | minor | M2 does not say which realised boundary is used when two lie within +/- 1 bar of a declared boundary. | The nearest; on a tie, the earlier. |
| 215-4 | minor | "mean vel over the range's note-ons" can be read as a mean of bar means; the expected 12.09 needs the note-weighted mean (the bar-weighted reading gives 11.65). | Say "note-weighted mean velocity". |
| 215-5 | minor | Partly declared ENERGY (some sections with, some without) is not covered. | Sections without ENERGY are left out of M4; M4 still needs at least 3 distinct values among the rest. |
| 215-6 | minor | The scope file's status vocabulary (`in_scope`, `no_plan`, `no_mid`) has no value for hash mismatch or unreadable files named in section 7. | Add `hash_mismatch` and `unreadable`. |

## RP-216 Context-aware regeneration

| # | Sev | Finding | Fix |
|---|---|---|---|
| 216-1 | major | P1 and P2 have no distance limit, and the fixtures mute the harmony track next to several regions: F2 KEYS, F3 CHORDS and F4 KEYS have no notes in the 8 bars after region (b), so P2's "after note" sits at bars 29, 33 and 29; F2 and F4 KEYS have no notes in the 8 bars before region (c), so P1's "before note" is at bar 20. Those 25 pairs measure a join across 8 or more silent bars, and dropping them later would be a forking path. | Fixed now: the before or after note must start within 1 bar of the region edge, otherwise that measure is "not applicable" for the pair (counted). The expected count of such pairs is 25 per arm (5 regions x 5 seeds). |
| 216-2 | major | Arm B is "arm A plus the declared context of MG-1061/1062", but which context kinds are switched on, how, and whether arm A runs on the same binary with context off are left to the binding note, which "changes no measure" yet fixes the arm. | Fixed now: both arms run on the same binary; arm A with every MG-1061/1062 context input off, arm B with all three (neighbouring notes, motif, other-role onsets) on at their defaults. If the landed binary lacks one, the run waits or the gap is a dated deviation note before the first pair. |
| 216-3 | major | Three primary join measures plus D_lock with no reading rule: a write-up can pick whichever measure favours B. | Fixed sentence rule: "B is described as smoother only if the median paired difference favours B on both P1 and P2 and B-better exceeds B-worse on both; otherwise the result is described as mixed or no difference. Any D_lock > 0 in B is reported first." |
| 216-4 | major | Which pairs enter the P1-P3 and S1-S2 medians is not fixed (pairs with D_lock > 0? failed in one arm?), and the report table has no "Identical" column although section 6 requires it. | Medians and counts use pairs complete in both arms, including lock violations, with a second line excluding them; add an "Identical" column. |
| 216-5 | minor | S3 is defined only by the binding note. | Acceptable as a secondary measure; the binding note must name the field and its direction before the first pair. |
| 216-6 | minor | D_lock "changed" does not cover notes added or deleted outside the region. | Count notes in either song but not both (each added, deleted or changed note = 1). |
| 216-7 | minor | S1 calls every note ending exactly at the region end "cut", but a note may end there legitimately. | Rename to "notes ending at the region end"; no cut claim. |

## RP-217 N1, N3, N5

| # | Sev | Finding | Fix |
|---|---|---|---|
| 217-1 | blocker | N1 never defines when a defect exists. No trigger is given for plan-invalid (errors only, or warnings too?), compile-mismatch (any note difference from `smf diff`, or above a tolerance?), arrange-guard (no threshold for M11, `arrangement.register_collisions`, `seam.cadence_at_boundary`, M3 key, `song.melody_chord_tone_time`), or export (is `midi_key_approximated` a defect?). The unit "one defect" for the secondary count is also undefined. The source text does not define these either. The primary outcome (songs with at least one defect at each stage) cannot be computed without choices made after seeing songs. | Before any song is read, add a trigger table: one row per class with the exact output that counts (for example: any `error` diagnostic from lint or validate; any note difference in `smf diff --what notes`; M11 below a stated value; any `export_drop` line), and "one defect = one distinct diagnostic code or guard per song". |
| 217-2 | major | N1 repeatability: the 10% (at least 5) songs are not chosen by a fixed rule, "same labels" is not defined, and there is no rule for a mismatch. | Pick the first ceil(0.1 x N), at least 5, analysed songs in index order; same = identical (song, class, stage) sets; any mismatch is reported and the N1 labels are reported "not repeatable". |
| 217-3 | major | N1 sends failed and refused MIDI-lane songs to N3, but N3's strata list (RC1 stage 2, R-1..R-6, T1, T2) has no MIDI-lane strata. | Add MIDI frozen and MIDI optimised strata to N3 (or state that MIDI-lane failures are counted in N1 only). |
| 217-4 | major | N3's primary "converted = accepted or correctly classified" has no reference for "correctly": who or what decides the true failure class? | Fix the reference: the recorded `stop_reason` / `stop_reason_raw` and error code define the true class; "correctly classified" = the current code's class code equals the class mapped from those fields by a mapping table written before the run. |
| 217-5 | major | N3's paths (a), (b), (c) have no precedence, and (c) depends on MG-1044 "once landed"; a runner could pick the path per cell after seeing which converts. | Fixed precedence a, then c, then b. Path c is used only if MG-1044 is in the run binary named in a dated note before the first cell, and then for every cell it applies to. |
| 217-6 | major | N3 path (b) runs `mgl repair` through the mock provider and counts the result as "accepted"; mock output never counts as a real model. | Report path-(b) conversions in their own column; "accepted" in the primary counts only parse/validate/lint success of the recorded text with no repair. |
| 217-7 | major | N5's inputs ("the committed RC1 bench records") are not listed and no enumeration rule is given, and "record missing" needs a list of expected cells. | Before the run: a manifest of record files (path, commit, sha256) found by a stated rule, and the expected cell list from each entry's registered design (entry x arm x prompt x seed); "record missing" = expected cell with no record. |
| 217-8 | minor | N1 compile-mismatch: the kept .mid may legitimately differ from a fresh compile if the lane applied later steps; the source of "the recorded seed" is not named. | Name the seed field and state that only lanes whose kept .mid is the direct compile output are compared; others are "not comparable" (counted). |
| 217-9 | minor | N1's guard "M3 realised key" clashes with RP-215's M3 (boundary hit rate). | Call it "realised key vs brief key (REV-12 M3)". |
| 217-10 | minor | N3 does not say when a cell "needs a new call". | A cell whose recorded response has no text to replay (for example the stop came before a final turn). |
| 217-11 | minor | N5 "harness acceptance" is not defined. | The registered entry's own accepted rule as recorded in its report (name the field). |
| 217-12 | minor | N5 primary "/ all cells": whether "record missing" cells are in the denominator is not said. | All expected cells, record-missing included, with a second line excluding them. |

## Spec folders

The FR/SC lines in `specs/rp-213..217-*/spec.md` match the protocol text; the findings above apply to both. The
"TBD"-style search found no "TBD" or "chosen later" text, but three items are in effect left open without a deviation
note: RP-213's R11 bound (213-5) and generator (213-1), and RP-216's arm settings (216-2). No spec file needs an edit;
the deviation notes in the protocols are enough, and they change no FR or SC id.
