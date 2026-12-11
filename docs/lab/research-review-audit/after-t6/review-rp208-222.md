# Non-writer methods review: RP-208, RP-210, RP-211, RP-212 and RP-218..RP-222 (before any run)

Date: 2026-12-10 (EST). Reviewer: a doc-only non-writer agent; it wrote none of the reviewed files.

Outcome-blind statement: written without opening rulings-2026-12-10.md, any cells file, MidiGenesis-out, any lane log,
any run folder or run output, and without opening, listing or searching any held-out path. Nothing was built, sent
or bought. 0 USD. The only things run were the four Python blocks printed in the reviewed records, copied to a scratch
folder and run with `python -I` to recompute their stated numbers.

Subject: the protocols fixed at commit e5f633a17 in `docs/lab/research-review-audit/after-t6/` (rp-218..rp-222) with
their `specs/rp-218..222-*/` folders, and the records `rp208-method10-table3-check.md`, `lanes/t1-t2-analysis-plan.md`
(RP-210), `rp211-metric-falsification-residue.md` and `rp212-qwen-critique-calibration.md`.

Severity: **blocker** (the protocol cannot be run as written or the result could be chosen after seeing data with no
guard), **major** (a measure, rule or input is open or can be bent after data; fix before the run), **minor** (wording,
precision or reporting; fix when convenient, before the run if cheap).

## 0. Summary

| Protocol | Blocker | Major | Minor | Arithmetic recomputed |
|---|---|---|---|---|
| RP-208 | 0 | 0 | 3 | 36/36 limits and the code sha256 reproduced |
| RP-210 | 0 | 2 | 6 | 3 code sha256 values and every synthetic number reproduced |
| RP-211 | 0 | 2 | 3 | 19 = 21 - 2; 103 = 124 - 21; hand counts checked |
| RP-212 | 0 | 2 | 5 | 104 versions, 312 sends, 144 units, kappa 4/7, bootstrap and Wilson reproduced; sha256 matches |
| RP-218 | 0 | 4 | 3 | 8 comparisons, 12 fixtures |
| RP-219 | 0 | 2 | 4 | 96 calls = 4 cells x 12 prompts x 2 seeds: correct |
| RP-220 | 0 | 4 | 2 | 7 measures, 14 planted cases |
| RP-221 | 0 | 3 | 3 | base song B and all 24 fixture definitions checked |
| RP-222 | 0 | 2 | 3 | 7 legs |
| All (cross-cutting) | 0 | 0 | 1 | |
| **Total** | **0** | **21** | **33** | no arithmetic error found |

Common pattern (counted once per protocol below): the song or album input lists for RP-218, RP-220 and RP-221 are
named by the lead after T6, by a person who may already have seen the outcomes. Each protocol needs an inclusion rule
fixed now, so the lead supplies hashes, not choices.

## 1. RP-208 (method 10 check against Newcombe 1998 Table III)

Recomputed: the §3.1 block saved with a final newline has sha256 a128a30c…1cc6 as stated; its output matches all 36
row-method limits and phi values in §3.2 to six decimals. Spot differences to the printed values (for example
(36, 14, 0, 0) method 8 upper 0.416651 against 0.4167, difference 0.000049) confirm "largest difference 0.000049". The
slip row (1, 97, 1, 1) has eh = 1 < fg = 97, so method 10 equals method 8, as stated.

| # | Sev | Finding | Fix |
|---|---|---|---|
| 208-1 | minor | §6.1 gives the receipt command as a grep pattern with a regex alternation (backslash-bar); the reader must type a regex. | Replace it with four plain searches, one per phrase ("method 8", "method 10", "method-8", "method-10"), case ignored, and list the hits. |
| 208-2 | minor | The printed values come from one transcription (b11) and the PDF is not cached, so the slip row may be a transcription slip rather than a printing slip. | Label the row "printed or transcribed slip, unresolved until T012" until the cached copy is checked. |
| 208-3 | minor | The between-implementation tolerance loosens to half a unit of MG-1129's own last decimal, which engineering chooses; z is recorded but no rule says what a different z does. | Cap the tolerance at 0.00005 whatever MG-1129's precision, and state that a z other than 1.959964 is reported and the row is judged at research's z with the same cap. |

## 2. RP-210 (T1 and T2 analysis plan)

Recomputed: `t2_boot.py`, `t1_check.py` and the RP-208 block hash to the stated sha256 values. `t2_boot.py` prints
points 0.296834, 0.895833, 1.020833 and intervals (0.286311, 0.307161), (0.6875, 1.104167), (0.791667, 1.25), as §6.3.
`t1_check.py` prints the golden (0.056156, 0.329207) and the toy 90% rows (0.018311, 0.273456) and (0.025025, 0.267412).
T1-R7: 3/60 = 5%; 5% of 30 = 1.5, rounded down 1. T2: 12 briefs x 2 seeds = 24 blocks x 4 = 96 rows; floor(2n/24) =
2 at 24 blocks, 1 at 12.

| # | Sev | Finding | Fix |
|---|---|---|---|
| 210-1 | major | Rules sourced "ruling ____" or "b4 default, no ruling" may be "confirmed or replaced" by the research lead before T6. T1 has already run (a working note exists) and the rulings file may hold outcomes, so a replacement could be chosen after seeing T1 or T2 values. | Allow only "confirm" or "withdraw (rule then reads: not applied)" for these rules. Any change to a rule's text is a dated amendment that states whether its author had read t1-report.md, the rulings file or any T1/T2 value; if yes, the amended rule is reported beside the original, never instead of it. |
| 210-2 | major | T1-R9 (tools USD per accepted cell <= 2 x direct USD per accepted cell) is undefined when the direct arm, or the tools arm, has 0 accepted cells. | State it now: direct 0 accepted and tools > 0 → (c) holds; tools 0 accepted → (c) fails; both 0 → (c) "undefined", verdict sentence "no benefit per USD shown". |
| 210-3 | minor | h (loop_limit hits) is used in T2-R4, T2-R7 and the code but never defined in T2-R3. | Define h = number of role loops in the song ending in `tool.loop_limit`; a = approved proposals in the song. |
| 210-4 | minor | T2-R9 "mean f at 1500 (both turns)" and "mean USD per song" do not say the unit: mean over complete blocks of the two-cell mean, or over all songs; nor what a block with an undefined f contributes. | Write: mean over complete blocks with defined f of the mean of f(1500,4) and f(1500,8); USD over all songs of complete blocks. |
| 210-5 | minor | T1 has verdict sentences (T1-R10); T2 has none, so the T2 wording is open. | Add T2 verdict sentences for: both rules hold; tokens holds only; turns holds only; neither. |
| 210-6 | minor | The T2 synthetic check plants only positive effects, so it never shows the interval failing to exclude 0. | Add a null planted table (tokens effect 0, turns effects 0) and record that each interval includes 0. |
| 210-7 | minor | The b4 source sha256 is truncated (885d4f08…4305) and cannot be checked by a reader. | Give the full 64-character sha256. |
| 210-8 | minor | T1-R12 takes "the last attempt that reached the model": if two attempts ever both reach the model, a second sample replaces the first. | Use "the first attempt that produced model output"; later attempts are listed, never used. |

## 3. RP-211 (metric-falsification residue)

Recomputed: 21 named - 2 excluded = 19 rows; 124 - 21 = 103 out of scope. C05 4/15 → 12/15 (16 notes, 15 intervals,
8 turned to steps); C11 12/24 = 0.5; C17 an even spread 40..120 has a 5th-95th span of 72, 72/127 = 0.567 ("about
0.57"); C04 0.50 + 40/64 = 1.125, clamped to 1.00.

| # | Sev | Finding | Fix |
|---|---|---|---|
| 211-1 | major | Fixtures are written after T6 (task T007) with the released binary available, and nothing forbids running `studio analyze` on draft fixtures before hashing them. A fixture could be adjusted until its metric "holds". | Commit all 38 fixture files and their hand counts (sha256 in §5) before the first analyze call on any of them; log every analyze call with time; a fixture changed after any analyze output is a dated amendment that keeps and reports the first result. |
| 211-2 | major | The hand counts A → B are pre-registered but the verdict ignores them; any move above 1e-9 "holds", so a metric that moves a negligible amount, or to a value the card does not predict, still holds and a mismatch can be explained after the fact. | Add a fixed second column: "agrees with hand count within 0.01 (yes / no)". A "no" is reported beside the verdict and handed to engineering; it is never re-explained into a "yes". |
| 211-3 | minor | Some hand counts are not exact: C01 assumes the metric counts only the 16 on-beat notes (the melody has 32 quarters); C07 says "±2" (signed or unsigned sizes change the base entropy) and "about 2 each" over 13 sizes with 24 intervals. | Write the exact note and interval lists for C01 and C07, and say whether interval size is signed. |
| 211-4 | minor | The command flags are "confirmed from the released catalog at T6" with no rule if they differ. | State: if the flags differ, the documented equivalent is fixed in a dated line before any fixture is scored. |
| 211-5 | minor | Every case expects "+", so no case checks that a metric stays still when its construct does not change. The "side effects" column already names expected-unchanged metrics (for example C02 stepwise share, C14 section contrast). | Report those declared-unchanged metrics as a descriptive stability row (no verdict). |

## 4. RP-212 (local-Qwen critique calibration)

Recomputed: 8 bases x 6 classes x 2 sizes = 96 faulted + 8 clean = 104 versions; 104 x 3 seeds = 312 sends; units
96 positive + 8 x 6 = 48 negative = 144; 18 units per base. S1: a = 72, d = 42, po = 114/144, flagged 78, pe =
(78 x 96 + 66 x 48)/20736 = 10656/20736, kappa = 5760/10080 = 4/7 = 0.571429. The §4.3 block hashes to b52825ab…1092;
run on S1 with round-robin songs it gives (0.538462, 0.619718), 0 undefined; Wilson 12/16 gives (0.505017, 0.898179).

| # | Sev | Finding | Fix |
|---|---|---|---|
| 212-1 | major | Family membership by name rules ("contains density, duration or articulation", "contains bass") can put one metric in two families, and the overlap rule is not stated; off-target and false-flag counts then depend on a choice made later. | State now: a metric may belong to several families; it counts for each; the amendment lists every member by exact name and every overlap. |
| 212-2 | major | No rule for a run that stops part way or a model-file change mid-run (only single-send failures are covered). | A model-file sha256 or LM Studio version change stops the run; only sends under the first recorded identity are analysed; units without a remaining seed are "no flag" and listed (as §3), and the share of such units is reported beside kappa. |
| 212-3 | minor | Temperature 0 with seeds 1, 2, 3: if the server ignores the seed the three sends are near repeats, so "seed agreement" and the majority add little. | Record per send whether the seed was honoured; describe the three sends as repeat sends if it was not. |
| 212-4 | minor | §4.2 says "no second verdict", implying a primary verdict, but no kappa threshold or decision is written. | Write "kappa and its interval are reported; no pass or fail verdict" (or fix a threshold now). |
| 212-5 | minor | The bootstrap resamples only 8 songs, and the S1 check spreads units evenly, so it shows the code works but not how wide a real interval may be. | Label the interval "approximate (8 clusters)" and add one synthetic table where songs differ. |
| 212-6 | minor | The bootstrap's draws depend on the Python version's random module; the version is not recorded. | Record the Python version with the result. |
| 212-7 | minor | "The released planting sizes" and the planting seed are not named. | Name both sizes and the planting seed rule in the §9 amendment before T009. |

## 5. RP-218 (REAPER comparisons)

| # | Sev | Finding | Fix |
|---|---|---|---|
| 218-1 | major | No planted control shows the comparison can give `mismatch`; every fixture is expected to match, so a comparator that always says `match` passes unnoticed. | Add a planted-mismatch fixture (for example the F01 readback compared with F01 with one note moved by 1 tick); the comparison is valid only if it gives `mismatch` there. |
| 218-2 | major | The mismatch cause (closed list) is chosen after seeing the difference, with no decision rule. | Fix the order now: receipt defect if a receipt hash fails; host rounding if every difference is within 1 tick after rescale or 1 ms; host import setting if a recorded import setting explains it; export defect if an independent read of the export differs from the fixture's source events; else unknown. A second reader confirms each cause. |
| 218-3 | major | C6 (take lanes) and C7 (stem set) have no fixtures in §3. | Define their fixtures now, or mark them `not_run (no fixture)` until a dated version adds them. |
| 218-4 | major | MIDI-lane derivatives come from a list the lead names after the MIDI lane closes. | Fix the inclusion rule now (for example every song in the named lane manifest for each build and T2 cell, in manifest order); the lead sends only hashes. |
| 218-5 | minor | Scope and detail gaps: which fixtures C1-C5 use (F01-F06 only, or all); F05 velocities and durations not listed; F12 "64 tracks or 200 bars" left to the tool; the rounding rule when rescaling ticks per quarter is not stated; F11's reference events are not named. | List the fixture set per comparison, the exact F05 values, one F12 size, "a non-integer rescaled tick is a mismatch (host rounding)", and F11's reference as the source event table. |
| 218-6 | minor | No stopping rule for a host crash or a partial run. | A crashed step is `not_run (host failure)`, retried once with the same script; rows already run stand. |
| 218-7 | minor | Stress fixtures F07-F10 (overlap, zero length, events after end) have no stated expectation, so any host normalisation reads as a finding chosen later. | State "no expected outcome; outcome recorded only" for F07-F12, or declare the expected label. |

## 6. RP-219 (local Qwen and formats)

Recomputed: Q1-Q4 each 12 prompts x seeds 11, 12 = 24; 4 x 24 = 96 calls. If Q3 and Q4 are `not_run (no released
converter)`, 48 calls run (24 if Q2 is also `not_run`).

| # | Sev | Finding | Fix |
|---|---|---|---|
| 219-1 | major | The commit e5f633a17 says "protocols fixed at this commit", but §4's 12 prompt slots are still `{id}`. The prompts can still be picked later, possibly with knowledge of how DEV prompts behaved in RC1 or T1. | Fill the 12 ids now with a mechanical rule (for example the first 12 ids of the lead's DEV list in its committed order) and treat the filled commit as the protocol sha; e5f633a17 is then a draft. |
| 219-2 | major | Admission is unequal: MGL must parse, resolve, pass ranges, compile and realise notes; ABC and JSON only need a converter to read more than 0 notes. The C-FMT contrast then measures the checks as much as the format. | Use one common outcome for C-FMT: converted notes pass the same range and realisation checks as MGL (or report both "more than 0 notes" and "passes MGL-level checks" for every format). |
| 219-3 | minor | The `rejected (stage)` stage names are not a closed list, and a Q2 reply whose JSON envelope cannot be unwrapped has no class. | List the stages (envelope, parse, resolve, range, compile, realise) and place unwrap failure under envelope. |
| 219-4 | minor | Call order is not fixed; server warm-up or drift can favour whichever cell runs first. | Fix the order: by prompt, then seed, with the cell order rotated per prompt. |
| 219-5 | minor | The Wilson interval treats 24 calls as independent, though they are 12 prompts x 2 seeds and the seed may not be honoured. | Label it approximate and add admitted counts per prompt. |
| 219-6 | minor | A quantisation change "stops the run" with no restart rule; a converter that "ships" later changes scope. | Restart only under a new dated version with the new quantisation in a separate table; a new converter enters only by a dated version before its cells run. |

## 7. RP-220 (album continuity)

| # | Sev | Finding | Fix |
|---|---|---|---|
| 220-1 | major | A3 "realised key signature" may mean the key-signature event or a key estimated from notes. FX-A3-F transposes the notes, so a check of the event alone could still say `holds`, and the measure would be marked invalid for the wrong reason (or the reading chosen after the fixture result). | Name the realised field: the released key-estimate command at its shipped setting, or the key-signature event, and make FX-A3-F change that field. |
| 220-2 | major | A4 has two parts (tempo band and key relation) but the planted fail only breaks the tempo; the allowed key relations are not listed. | List the relation names (for example same, relative, dominant, subdominant, parallel) and add FX-A4-F2 breaking only the key relation; A4 is valid only if both fails are `violated`. |
| 220-3 | major | H1 does not say which hooks form pairs (every hook pair within an album across tracks; same track across seeds; both) so the denominator is chosen later. | Define the pair set now, for example all unordered pairs of track hooks within one album and seed, plus the same track's hook across seeds. |
| 220-4 | major | Album outputs come from a list the lead names after E31/E32 report. | Fix the inclusion rule now (for example every recorded offline album of E31 in its manifest order); the lead sends only hashes. |
| 220-5 | minor | A2 does not say which value is a track's realised tempo when it has tempo changes. | State: the tempo at the track's first note (or every tempo event must equal the declared value). |
| 220-6 | minor | The H1 Wilson interval treats overlapping pairs as independent. | Label it approximate. |

## 8. RP-221 (symbolic checks)

Recomputed: base B ends at 3360 + 480 = 3840 = the declared end; its intervals are 4, 3, 5, 5, 3, 2, 2 (largest 5);
range 60-72; all in C major. S07-P's 1920 is the start of bar 2 (4 x 480); S07-F's 1000 is not. S11-F's 67 → 86 leap
is 19 > 12. S05-F ends at 4320 > 3840. S03-F's 60@240 overlaps 60@0. Each fixture breaks only its own check.

| # | Sev | Finding | Fix |
|---|---|---|---|
| 221-1 | major | Executors are "bound at release", and nothing stops trying several commands or mappings until each planted pair labels correctly. | Commit the binding before any fixture runs; one binding per version; a check found invalid stays invalid; a rebinding is a new dated version that reports the failed binding. |
| 221-2 | major | The input form per fixture is not stated (raw event file or MGL score exported by the released binary). Only S01-F says "event file". If S02-F or S03-F go through the exporter, it may drop or rewrite the zero-length or overlapping note, and the check reads invalid because the fixture never reached it. | State the form for each of the 24 fixtures; event-level fail cases are raw event files. |
| 221-3 | major | Songs come from a hashed list the lead names after T6. | Fix the inclusion rule now; the lead sends only hashes. |
| 221-4 | minor | How a song "declares" a range, drum map, lock set, leap limit or scale-only role is not stated. | Name the field (MGL plan field or a sidecar file) each declared input is read from. |
| 221-5 | minor | S04-F (velocity 0) is score-level; at event level a velocity-0 note-on is a note-off. If the parser accepts it and treats it as a note-off, the label is open. | State: S04 runs on the score only; acceptance with conversion counts as `pass` by the executor, so S04 is then `invalid`. |
| 221-6 | minor | S07's "bar starts" are defined only for one meter. | Bar starts come from the declared meter map. |

## 9. RP-222 (reproduction tracks)

| # | Sev | Finding | Fix |
|---|---|---|---|
| 222-1 | major | The outcome labels are only `exact`, `tolerance`, `unavailable`, and `unavailable` covers only legs that did not run, needed a patch or lacked inputs. A leg that ran with a `failed` entry fits no label, so every such leg is forced into a "label conflict". | Ask MG-1162 for a `failed` outcome label (or state which label a leg that ran and failed carries) and reserve "label conflict" for a true mismatch. |
| 222-2 | major | Tolerances, causes and verdict names come from REV-13 and reproduction-rules.md "never changed after an output is seen", but neither file is pinned by commit and sha256. | Pin both files (commit and sha256) in §1. |
| 222-3 | minor | "independent (verified)" overstates a same-team build; who judges the build log and host record is not said. | Rename it "independent build (verified), same team" and name the reviewer and the two documents required. |
| 222-4 | minor | W's manifest is at commit cddd8b152 while every leg is "from 3190b5597"; the link between the two is not stated. | Add one line: cddd8b152 records the manifest of binaries built from 3190b5597. |
| 222-5 | minor | No time limit or stall rule per leg, and no rule for the later legs when W is `unavailable`. | Add a time bound per leg; a `unavailable` W still counts as "filled and reviewed" so Linux legs may start. |

## 10. Cross-cutting

| # | Sev | Finding | Fix |
|---|---|---|---|
| X-1 | minor | RP-218..222 say the protocol sha is "the research lead's commit", while commit e5f633a17 (made by a doc agent) says "protocols fixed at this commit". Which sha goes in each Report header is open. | Name e5f633a17 as the protocol sha in each header line now (RP-219 excepted until 219-1 is fixed), or name the later commit and forbid edits in between. |

No plain-English problem was found beyond 208-1: no protocol asks the reader to type a regex, and the code blocks are
standard library only.
