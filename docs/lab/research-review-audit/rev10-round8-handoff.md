# REV-10 Round 8 handoff: oracles, goldens, fidelity fields and the chord-symbol decision

Status: research proposal, 2026-12-09, research/paper worktree. Research does not implement product code. Every item
below is a proposal for the engineering session. Nothing here allocates an MG id, edits a plan or registers a study.

Source note: `docs/lab/research-review-audit/rev10-fidelity-and-oracles.md` (cited as "rev10"), items S-1..S-12 at
rev10:328-339, with the design in rev10 sections 3.1-3.5 (rev10:196-315).

Plans checked (read with `git show`, not checked out):
- `docs/lab/engineering/rounds/round8/round8-plan.md` on `origin/round8/integ` at c4b46f8aa (MG-1000..MG-1101). Cited
  as "r8plan:line".
- `docs/lab/engineering/rounds/round8/round8-master-plan.md` on `origin/round8/refactor` at 73926b254. Cited as
  "master:line".
- Independence rules R1-R7: `docs/lab/round8/oracle-independence.md:19-31`. The guard test is
  `governance.oracle_independence` (`tests/oracles/CMakeLists.txt:37`, checker `cmake/OracleIndependence.cmake`, driver
  `tests/oracles/OracleIndependenceTest.cmake`).

Source evidence comes from `git grep` and line reads in this worktree. No build, test or run output was used.

## 0. Two points engineering should know first

1. **Arm names differ between the two study designs.** rev10 and the REV-14 draft use arms S, W, S-nolock, R0, E0 and
   Q (`rev14-new-study-protocol-draft.md:53-71`). The master plan section 7.3 uses B (basic lock-and-replace), C
   (contextual), A (whole-song technical control) and optional D (master:1104). The oracles (S-1..S-7) do not depend on
   the arm names. The fidelity fields (S-8) and controls (S-10) do. Build them keyed on mechanisms (lock table, request
   template, endpoint, provider-call count), not on arm letters. The arm-to-rule map is fixed at P03/P06.
2. **Two pilots exist.** The master plan has a free native B/C pilot on a nine-brief dev panel before registration
   (A5, master:1106). REV-14 has a paid pilot on 10 dev briefs after registration (`rev14...:273-284`). Section 13
   lists what each one needs.

## 1. Coverage summary

| Item | Title | Round 8 row | Coverage | Effort (rev10 / this note) |
|---|---|---|---|---|
| S-1 | O1 note-tuple layer on `mg_oracle_smf` | MG-1037 (+ MG-1038 boundary) | partial: pairing and vel-0 covered; tuple, PPQ, region, unclosed-note rules new | 3 h |
| S-2 | O2/O3 lock and edit-cost oracle | none (consumer: MG-1045) | new | 4 h |
| S-3 | Product-side P, D_lock, E and round-trip | MG-1045 (KIT-04) | partial: "independent file/lock/intent checks" named; the P, D_lock, E formulas are not | 4 h |
| S-4 | O5 scope-check oracle | MG-1049 (key finder) | partial: key covered; range, density, program, bar count, chord-at-bar new | 3 h + 2 h for chord-at-bar if kept |
| S-5 | Exact McNemar in `mg_oracle_stats` | MG-1047 (R8F33-AC02/AC03) | covered if the spec names McNemar | 1 h |
| S-6 | Hand-computed goldens G01-G21 and oracle spec review | research (no MG id) | research item | 4 h |
| S-7 | G01-G21 as pinned fixtures plus mutation log | none (SMF-level cases G09, G10, G14, G17 fit MG-1037) | mostly new | 2 h |
| S-8 | Per-arm fidelity fields and checker | MG-1044 (KIT-03 attempt lineage) | partial: attempt records exist; the three fields and the checker are new | 4 h |
| S-9 | Fidelity spec and pass rules into the protocol | research (P04-P06) | research item | 1 h |
| S-10 | Controls N1-N4, P1-P3 | none (consumer: MG-1045; P1 needs MG-1059) | new | 3 h eng + 2 h research |
| S-11 | Oracle-product acceptance rule into the protocol | research, owner/P08 | research item | 1 h |
| S-12 | Chord-symbol decision | none (would touch the MG-1038/MG-1039 shared file) | new decision | 1 h decision; 3 h if option A |

Engineering total about 27 h (rev10 said 25 h; +2 h for the chord-at-bar check in S-4). Research about 10 h. All 0 USD.

## 2. S-1: O1 note-tuple layer on the SMF oracle

**Finding.** rev10:205 (O1) and rev10:212-221 (rules) need note tuples (track id, pitch, onset, duration, velocity)
at 480 PPQ, with the GM program per track. The existing oracle does part of this.
- `tests/oracles/fileformat/smf.h:47-49`: `noteSpans` returns (on tick, off tick, key, velocity) per event list. It
  has no track id, no program and no PPQ normalisation.
- `tests/oracles/fileformat/smf.cpp:103-106`: a note-on with velocity 0 becomes a note-off. This matches rev10:213.
- `tests/oracles/fileformat/smf.cpp:167-186`: first-in, first-out pairing per (channel, key). This matches rev10:213.
  But a note-on with no note-off throws `SmfError("note-on without note-off")` (:182-183). rev10:214 wants the note
  ended at end of track and flagged.
- **Defect in rev10 G10 (rev10:243).** "96 PPQ with a tick that does not scale to 480" cannot occur. 480/96 = 5, so
  every 96-PPQ tick scales to an integer. The case needs a division that does not divide 480 (for example 384 or
  1000), or a 960-PPQ file with an odd tick (scaling down). S-6 must fix the case text.

**Proposed change.** Add a tuple layer beside `noteSpans` in `tests/oracles/fileformat/` (new source file in the
`mg_oracle_smf` target, `tests/oracles/CMakeLists.txt:22`). It must:
1. emit (track index, pitch, onset@480, duration@480, velocity) per note, plus the track's first GM program;
2. scale by integer arithmetic (tick × 480 / division); a remainder is a defect flag on the file, never a rounding;
3. end an unclosed note at the track's end-of-track tick and set a flag (keep the existing strict mode for the
   current parity cases, so `governance.r6_oracle_smf_parity` stays at 23/23);
4. report the tempo and metre maps apart (not in the tuple);
5. assign region membership by onset, half-open [start, end);
6. exclude channel from the tuple (rev10:218).
Add a `--tuples FILE.mid` mode to `smf_main.cpp` that prints the tuples as canonical JSON.

**Acceptance test (planted cases, expected values written before code).**
- T1: format 1, 960 PPQ, one note on at tick 960, off at 1440, velocity 90, track 1, program 0 → one tuple
  (1, 60, 480, 240, 90), program 0.
- T2: same music at 480 PPQ → byte-identical tuple JSON to T1.
- T3: 384 PPQ, a note on at tick 1 → defect flag `ppq_not_integral`, tick 1, division 384.
- T4: one channel, pitch 64: on@0, on@100, off@200, off@300 → tuples (0, 200) and (100, 200) as onset/duration,
  that is (64, 0, 200) and (64, 100, 200) (FIFO).
- T5: running status with velocity-0 offs encodes the same notes as T4 with 0x80 offs → identical tuples.
- T6: note on at 0, no off, end of track at 1920 → tuple duration 1920 and flag `unclosed_note` with the tick.
- T7: region [960, 1920); notes with onsets 959, 960, 1919, 1920 → only 960 and 1919 are inside.
- T8: same file with the note's channel changed from 0 to 5 → identical tuples.
- Negative: the existing nine `tests/oracles/fileformat/planted/corrupt_*.mid` files still fail with their current
  reasons.

**Independence.** R1: stays inside `mg_oracle_smf`, standard library only, no `src/midi` include. R2: there is one
practical pairing method, so the spec cites SMF 1.0 and states that the author did not read `src/midi/smf.cpp`. R3:
T1-T8 are hand goldens with sha256. R4: the current Python parity baseline (`parity-baseline.json`) must still pass.
R5: no tables. R6: exact. R7: research reviews the spec before implement.

**Placement.** Extend **MG-1037** (r8plan:173-175: "oracle contract byte fixtures, offsets in oracle errors, reporting
pairing mode"; R8F11-AC01/AC02/AC05, master:737-741). Its scope names pairing and vel 0 but not the tuple, PPQ,
region or unclosed-note rules, so those go in by an amendment note. The product-side compare belongs to MG-1038
(r8plan:177-179).

**Effort.** 3 h.

## 3. S-2: O2 and O3, locked-material and edit-cost oracle

**Finding.** rev10:206-207 define O2 (L, O, P, D_lock by multiset counts) and O3 (R_scope, E, E_max, acceptable
flag). The formulas are in `rev14-new-study-protocol-draft.md:77-114`. No oracle computes them. `git grep` finds no
`d_lock`, `lock_preserv`, `edit_cost` or similar in `src`, `tools` or `include`. The closest product output is
`skipped_locked` in `src/mcp/arrangement_tools.cpp:176`, which lists skipped tracks, not note survival.

**Proposed change.** New oracle target (for example `mg_oracle_lock`) registered with `mg_add_oracle_target` in
`tests/oracles/CMakeLists.txt`. It reads base SMF, output SMF and a lock/scope JSON (lock tracks, lock tick ranges,
N_scope, scope-check verdicts from O5). It reuses the S-1 tuple layer source, not product code. It computes:
- L and O as multisets of tuples in the lock set;
- P as integer numerator and denominator (|L ∩ O|, |L|);
- D_lock = |L \ O| + |O \ L| by sorted merge of tuple lists (rev10:220-221; the spec states the product's structure
  if it is also a sorted merge);
- R_scope, E, E_max = N_base + N_scope, and the acceptable flag.
A locked track missing from the output contributes all its notes to L \ O.

**Acceptance test.** Base song for G01-G08: one locked track with n = 8 notes. Base for O3 cases: N_base = 40,
N_scope = 10, three scope checks.

| Case | Planted change | Expected |
|---|---|---|
| G01 | none | P = 8/8, D_lock = 0 |
| G02 | one locked pitch +1 | P = 7/8, D_lock = 2 |
| G03 | one locked velocity +1 | P = 7/8, D_lock = 2 |
| G04 | one locked onset +1 tick | P = 7/8, D_lock = 2 |
| G05 | one locked duration -1 tick | P = 7/8, D_lock = 2 |
| G06 | one locked note deleted | P = 7/8, D_lock = 1 |
| G07 | one note inserted inside the locked range | P = 8/8, D_lock = 1 |
| G08 | base has two identical locked notes (n = 2); output keeps one | P = 1/2, D_lock = 1 |
| G11 | tracks reordered | P = 8/8, D_lock = 0 |
| G16 | two locked tracks of 4 notes; one missing | P = 4/8, D_lock = 4 |
| G18 | locks intact, all 3 scope checks pass | E = 0, acceptable |
| G19 | locks intact, 1 scope check fails | E = 10 |
| G02 + G18 | one locked pitch +1, scope passes | E = 2, not acceptable |
| G17 | corrupt output | E = 50 |
| G20 | no output | E = 50 |

Note on G08: rev10:241 gives only D_lock = 1. P = 1/2 follows from the multiset definition and is added here; S-6
confirms it.

**Independence.** R1: own target, standard library only; `governance.oracle_independence` must list it and still
detect the planted cases (its pass text is `3/3 planted cases detected`, `tests/oracles/CMakeLists.txt:44`; if a new
planted case is added, the expected count changes with it). R2: sorted merge on the oracle side; the spec names the
product method. R3: the table above, pinned by sha256 through S-7. R4: no old Python oracle exists, so R4 is "not
applicable; R3 and the mutation log carry the weight" and the spec says so. R5: no shared constants. R6: integers
exact; P compared as numerator and denominator. R7: research reviews before implement. The author does not read the
product function written for S-3.

**Placement.** New. The consumer is **MG-1045** (KIT-04, r8plan:207-209; master:347 "Independent file/lock/intent
checks"). It can also serve the "independent event diff" evidence of R8F14-AC01 in **MG-1059** (master:767,
r8plan:271-273). Engineering should allocate it in G11 (independent oracles) after MG-1037.

**Effort.** 4 h.

## 4. S-3: Product-side P, D_lock, E and round-trip

**Finding.** rev10:331 and rev10:208 (O4). The oracle side needs a product side to compare with. The product has no
P, D_lock or E command (same `git grep` as S-2). The product SMF import exists (`src/midi/smf.cpp`), so the round
trip can use it.

**Proposed change.** Add the product computation to the kit verify step (`tools/evidence/kit/verify`, MG-1045) or a
`studio` command. It uses the product SMF import and its own diff structure. It writes the same canonical JSON fields
as the oracle: `L_size`, `O_size`, `P_num`, `P_den`, `D_lock`, `R_scope`, `N_scope`, `N_base`, `E`, `acceptable`,
`round_trip_ok`, one verdict per scope check. A compare step diffs product and oracle JSON field by field.

**Acceptance test.** The product reproduces every value in the S-2 table and S-1 T1-T8 exactly. Round trip: export
a 3-track, 24-note fixture, re-import, and compare O1 tuples with the product re-import → 24/24 equal. Planted
mutation: the compare step is fed one product value off by one (D_lock 2 → 3 on G02) → compare reports exactly one
mismatch, field `D_lock`, case G02.

**Independence.** This is the product side, so R1-R7 bind the oracle, not this code. Two rules still apply: it must
not include oracle sources (the reverse contamination), and its expected values come from the S-6 hand table, not
from oracle output.

**Placement.** **MG-1045** (KIT-04/05, r8plan:207-209). Its scope names independent lock checks and an exact paired
report with an all-attempt denominator (master:347). The P, D_lock and E fields are not named there, so they go in
by amendment.

**Effort.** 4 h.

## 5. S-4: O5 scope-check oracle

**Finding.** rev10:209 and REV-14 section 4.2 (`rev14...:98-101`) need key and mode, pitch range, notes per bar, GM
program, bar count and "named chord at a named bar".
- R2 problem for key. The product's default profile is Krumhansl-Kessler (`include/midigenesis/analysis/key_estimate.h:24`
  `enum class KeyProfile { Kk, Temperley }`, default `Kk` at :29). The product also has Temperley
  (`src/analysis/key_estimate.cpp:20-21`). The Python reference offers kk, temperley and "as"
  (`scripts/experiments/theory_reference/theory_reference.py:38-44`), and marks "as" as `unverified` (:44). So a
  "different documented profile method" (R2) must be neither KK-Pearson nor Temperley-Pearson, and the only third
  option today is unverified.
- No chord labeller from notes. The reference takes chords as input (`theory_reference.py:165-169` reads a `chords`
  list with a given `roman`). It does not label chords from notes. So "named chord at a named bar" has no independent
  checker yet. This links to S-12.
- No `mg_oracle_theory` exists yet. It is MG-1049 (r8plan:225-227).

**Proposed change.** Add a scope-check layer on top of `mg_oracle_theory` and the S-1 tuples:
1. key and mode by a third profile method with a cited source, verified against its published examples before use
   (or, if none is verified in time, by the KK profile with a different match function, stated as the weaker R2
   case);
2. range, notes per bar, program and bar count by plain counting on O1 tuples;
3. chord at a bar: either an independent pitch-class-set labeller with a closed vocabulary written from a cited
   source, or the check is dropped from the closed list (research rules at P04 with S-12).

**Acceptance test.**
- K1: C major scale, quarter notes, 2 bars → C major.
- K2: A harmonic minor scale with G# → A minor.
- K3 (metadata trap): K1 notes with a D major key-signature meta event → C major (notes only).
- K4 (ambiguous): C-E-G repeated only → reported ambiguous or with its tie set, never a forced single key.
- K5: published worked examples from the chosen profile's source → the published key for each (this is G21).
- R1: track of pitches {60, 64, 67, 72} → range [60, 72]. D1: 16 notes over 4 bars → 4.0 notes per bar.
- PR1: track program 33 → program 33. B1: scope 8 bars at 4/4, 480 PPQ → bar count 8.
- C1 (only if the chord check is kept): bar with {C, E, G, B♭} → C7; bar with {C, E♭, G} → Cm.
- Negative: each check fails on the base song of every pilot brief (N4 of S-10).

**Independence.** R1: own target or inside `mg_oracle_theory`, standard library only. R2: the profile choice above;
the spec says which R2 case applies. R5: profile values typed in from the cited paper, never copied from
`src/analysis/key_estimate.cpp`. R3: K1-K5 and C1 hand goldens. R4: parity with `theory_reference.py` on kk/temperley
for the cases it covers. R7: research reviews the profile choice and the vocabulary.

**Placement.** Key part: **MG-1049** (r8plan:225-227, R8F34-AC01 "Key finder ... Metadata trap and modal ambiguity",
master:902). The counting checks and the chord check are new. They can be one small new feature after MG-1049, or an
amendment to MG-1050 (consumers, r8plan:229-231).

**Effort.** 3 h after the MG-1049 port; +2 h if the chord-at-bar check is kept.

## 6. S-5: Exact McNemar in the stats oracle

**Finding.** rev10:211 and :333. The master plan names exact McNemar for the study (master:1108). The product has it
(`include/midigenesis/analysis/experiment_stats.h:213` `mcnemarExact`; `src/analysis/experiment_stats_proportion.cpp:2`)
and the Python oracle has it (`scripts/experiments/stats.py:72`). The C++ stats oracle does not: `git grep -i mcnemar`
under `tests/oracles` finds nothing.

**Proposed change.** Add exact McNemar to `mg_oracle_stats` as a two-sided and one-sided binomial test on the
discordant counts, by direct enumeration of binomial(b + c, 1/2) terms with integer arithmetic until the final
division.

**Acceptance test.**
- b = 8, c = 1, two-sided → p = 20/512 = 0.0390625 exactly.
- b = 8, c = 1, greater → p = 10/512 = 0.01953125.
- b = 6, c = 0, two-sided → p = 2/64 = 0.03125.
- b = 5, c = 5, two-sided → p = 1 (capped at 1).
- b = 0, c = 0 → p = 1, with the convention stated in the spec.
- Negative: b = -1 → refused. Planted wrong product value (0.0390625 → 0.039) → caught by the parity step.

**Independence.** R2: product method to be stated; the oracle enumerates. R3: the values above are hand-computed and
checkable against any binomial table. R4: parity with `stats.py:72` before the Python side is retired. R6: exact
equality for p as a rational where possible, else the R8F33-AC06 tolerance (master:898), stated before.

**Placement.** **MG-1047** (r8plan:217-219: "paired exact, proportions"; R8F33-AC02 paired exact and AC03 exact tests
on contingency tables, master:894-895). Covered, provided the MG-1047 spec names McNemar explicitly.

**Effort.** 1 h.

## 7. S-6: Hand-computed goldens and oracle spec review (research)

**Finding.** rev10:334. R3 and R7 need hand values and a research review before implement. Two corrections are
already known: G10 cannot occur at 96 PPQ (section 2), and G08 needs P = 1/2 added (section 3).

**Proposed change.** Research writes the case file for G01-G21, T1-T8, K1-K5, C1 and the McNemar cases, with base and
output note lists and expected values. A second research pass recomputes a sample of at least 5 cases by hand. The
file is pinned by sha256 and handed to engineering.

**Acceptance test.** Every case has a written derivation line. The second pass agrees on every sampled value. G10 is
restated at 384 PPQ.

**Independence.** R3 and R7 directly. The authors read the protocol and SMF 1.0, not product code.

**Placement.** Research. No MG id. It precedes S-1, S-2, S-4 and S-7 implement.

**Effort.** 4 h.

## 8. S-7: Pinned fixtures and the mutation log

**Finding.** rev10:226-257 and :335. The goldens must be files, pinned by sha256, and each must have a planted wrong
product value that both sides catch (rev10:256-257). `tests/oracles/stats/stats.h:25` (`struct Perturb`) and
`tests/oracles/stats/main.cpp:33` (`--perturb`) show the pattern. G17 can reuse
`tests/oracles/fileformat/planted/corrupt_*.mid` (nine files).

**Proposed change.** Encode the S-6 case file as small SMF fixtures plus a JSON expectations file under
`tests/oracles/` (lock oracle folder). Add a ctest that runs both oracle and product on each case and a `--perturb`
run per case.

**Acceptance test.** 21 of 21 cases pass on both sides. 21 of 21 perturbed runs fail on both sides with the
perturbed field named. The fixture manifest sha256 equals the value in the S-6 hand-off.

**Independence.** R3 (pinned goldens), R6 (exact), and the mutation log of oracle-independence.md section 4.

**Placement.** New, with S-2. The SMF-level cases G09, G10, G14 and G17 can sit in **MG-1037**'s byte fixtures
(r8plan:175).

**Effort.** 2 h.

## 9. S-8: Per-arm fidelity fields and a checker

**Finding.** rev10:259-276 and :336. Fidelity needs three fields that no record has today. `git grep` for
`lock_table`, `request_template` or an endpoint-host field in the attempt path finds none. What exists:
- `tests/tools/real_validation.cpp:500` writes `response_model` per call;
- `tests/tools/real_validation.cpp:945` keep-copy header has `d_candidate` and `model_id`;
- `src/evolution/comparative_benchmark.cpp:841` writes `tool_calls` per cell;
- lock refusals carry `ws.service.locked` (`src/cli/studio_edit.cpp:118`, `src/cli/studio_plan.cpp:267`).

**Proposed change.** Add to each attempt record, written before dispatch where possible:
- `lock_table_sha256` (canonical hash of the workspace lock table at apply time; empty table has a fixed hash);
- `request_template_sha256` (hash of the request bytes with brief-specific slots blanked);
- `endpoint_host` per provider call;
- `provider_calls` (count of wire-log lines for the attempt);
- `output_sha256` and `base_sha256`;
- requested, pinned and served model id.
Add a checker command that applies per-arm pass rules from a rules file (data, not code), so the rules can follow
the arm names fixed at P06.

**Acceptance test.** Planted attempt records:

| Record | Expected |
|---|---|
| locked arm, lock hash = brief lock-set hash | pass |
| locked arm, lock hash = empty-table hash | fail `lock_not_applied` |
| no-lock ablation, request hash ≠ locked arm's for the same brief | fail `request_differs` |
| whole-song arm, non-empty lock table | fail `lock_applied` |
| null control, output sha256 ≠ base sha256 | fail `output_not_base` |
| offline arm, provider_calls = 1 | fail `provider_called` |
| local arm, endpoint_host = 192.168.1.5 | fail `non_loopback` |
| served model ≠ pinned | fail `model_mismatch` |
| 1 failure in 20 cells of one arm | 5%, not flagged |
| 2 failures in 20 cells | 10%, flagged for the summary |

A fidelity failure never removes the cell from the ITT set; the checker output lists it, and a per-protocol view
drops it (rev10:274-276).

**Independence.** The checker reads records only and links no generator code. It is not an R1-R7 oracle, but its
expected outcomes come from the planted table, not from running the checker.

**Placement.** **MG-1044** (KIT-03, r8plan:203-205: attempt lineage, artifact integrity; R8F32-AC01..AC06,
master:1004-1009). The record exists there. The three new fields and the rules checker are new scope, by amendment
or a small new feature after MG-1044. The served-model check overlaps **MG-1078** (authorization record,
r8plan:355-357).

**Effort.** 4 h.

## 10. S-9 and S-11: protocol text (research)

**S-9 finding.** rev10:259-276 and :337. The pass rules must be in the protocol before the pilot. **Change.** Research
writes the per-mechanism rules of S-8 into the protocol draft at P04-P06, mapped to the final arm names.
**Acceptance.** Every arm has a rule. Every rule names its record field. **Placement.** Research. **Effort.** 1 h.

**S-11 finding.** rev10:292-311 and :339. The oracle-product acceptance rule (exact integers, decisions identical,
disagreement classes, "measurement not agreed") must be in the protocol. Item 6 (primary analysis uses the oracle
values, rev10:304-305) needs the owner or the P08 reviewer. **Change.** Research writes rev10 section 3.5 into the
protocol. **Acceptance.** The protocol names the oracle targets and the S-7 fixture sha256, and item 6 has a recorded
decision. **Placement.** Research; owner or P08 reviewer for item 6. **Effort.** 1 h.

Independence for both: R6 (thresholds never widened after a failure, rev10:311).

## 11. S-10: Negative and positive controls

**Finding.** rev10:278-290 and :338. No generator for N1-N4 or P1-P3 exists. N2 and N3 must use offline outputs only
(rev10:290).

**Proposed change.** A 0 USD generator that, per dev brief, writes:
- N1: the base song as output (R0);
- N2: each offline-arm output scored against a different brief's base and lock set (fixed derangement seed);
- N3: offline-arm outputs with k = 1, 2, 5 locked pitches changed by +1;
- N4: scope checks run on the base song;
- P1: the engine's scope-only regeneration with locks;
- P2: a hand-made acceptable edit for 10 briefs (research supplies the notes).
Research writes the expected values per brief before the generator runs.

**Acceptance test.** On a dev brief with n = 20 locked notes, N_scope = 12, 3 scope checks:
- N1 → P = 20/20, D_lock = 0, E = 12, all 3 checks fail;
- N3 k = 1, 2, 5 → P = 19/20, 18/20, 15/20; D_lock = 2, 4, 10;
- N4 → 3 of 3 checks fail;
- P1 → D_lock = 0 (any other value is a product defect, reported);
- P2 → E = 0;
- N2 → P < 1 on every deranged pair, at the pre-written value.
Both product and oracle reproduce every value.

**Independence.** Expected values from research (R3 style), never from a first run. The generator links no oracle
code, and the oracle reads only its files.

**Placement.** New. Consumer **MG-1045** (KIT-04 "negative metadata/scope faults", master:347). P1 needs scoped
regeneration with locks, **MG-1059** (r8plan:271-273).

**Effort.** 3 h engineering + 2 h research.

## 12. S-12: Chord-symbol decision

**Finding.** rev10:222-224 and :340. REV-14 compares locked chord symbols as a secondary (`rev14...:86-87`). An SMF
has no chord map. The export writes only two text-like meta events in the conductor track: a type 0x01 text event
`mg:key` for keys the signature cannot hold (`src/midi/smf.cpp:373`), and type 0x06 section markers (:378). No chord
symbol is written. Chord locks live in the score (`include/midigenesis/mgl/harmony.h:57` "locked";
`include/midigenesis/generators/edit.h:22` `setChordSymbol`). So the oracle cannot see chord symbols from the SMF.

**Options (engineering proposes, research rules at P04).**
- **A. Write chord symbols as text meta events.** For example a type 0x01 `mg:chord <symbol>` event at each chord
  start, as `mg:key` is done. O1 reads them. This changes export bytes, so it must be a new, explicit export version,
  with old fixture hashes kept for the old version (CLAUDE.md fixture-hash rule). It touches `src/midi/smf.cpp`
  (shared file S12 of MG-1038) and the pack (MG-1039, S16).
- **B. Product-only secondary.** The changed-locked-chord count stays a product measure, labelled "product-only, not
  independently checked" in the protocol and report.
- **C. Chord labelling from notes in O5.** Needs the labeller of S-4 item 3 and only checks the sounded chord, not the
  symbol. It answers a different question.

**Research provisional view.** B, unless A lands as a versioned export before P06. The chord secondary is not a
primary, and A adds a byte-format change late. The final ruling is research's at P04.

**Acceptance test (option A, if chosen).** A 4-bar fixture with chords C, Am, F, G at bars 1-4 exports four
`mg:chord` events at ticks 0, 1920, 3840, 5760 (480 PPQ, 4/4); O1 reads exactly those four. The old export version
still produces its pinned hash. With one locked chord changed (Am → A), O1 reports 1 changed locked chord.
(Option B: the protocol text names the secondary as product-only; checked at S-11 review.)

**Independence.** Option A: R1 for the reader (O1 reads bytes only); the symbol itself is product-written, which the
spec states. Option B: no independence claim is made.

**Placement.** New decision item. If A: a small new feature after MG-1038, sequenced with MG-1039 on the shared files.

**Effort.** 1 h for the decision; about 3 h more if option A.

## 13. What must land before the pilots

**Before the paid pilot (REV-14 stage 2, `rev14...:276-279`).** rev10:294-298 require every golden and control to
pass on both sides before any paid call. The pilot also logs fidelity per cell. So:
- must land: S-1, S-2, S-3, S-4 (key and counting checks), S-6, S-7, S-8, S-10, S-12 (decision), and the research
  texts S-9 and S-11 in the registered protocol;
- S-5 must land before P06 freezes the analysis version (master:1123). The pilot reads no P or E (`rev14...:276`), so
  S-5 does not change pilot behaviour, but P06 comes first in practice.

**Before the free native pilot (A5, master:1106).** It needs "verified common safety ... actual MIDI and independent
checks". Minimum: S-1, S-2, S-3, S-6, S-7, and from S-10 the N1, N3 and P1 controls. P1 depends on MG-1059. S-8 and
S-12 can follow, because no provider is called and no chord secondary is scored there.

## 14. Not done here

- No MG id allocated, no plan or ledger edited, no spec written.
- No build, test, run output, holdout or private run repository opened.
- Record field names come from source code. Whether each is filled in real records is not checked here.

## Owner decisions and placements (relayed by the PM, 2026-12-09 evening)

The owner, in the PM session, verbatim:
1. "Add MG-1102 and 1103 (Recommended)". MG-1102 is S-2 + S-7: the O2/O3 lock and edit-cost oracle, fixtures G01-G21
   and the mutation log. MG-1103 is S-10: the controls, N1 and N3 first, and P1 after MG-1059.
2. S-12: "No, not checked (Recommended)", which is option B. There is no export change. The locked-chord count stays
   product-only and is labelled "not independently checked". Option A stays open for the 400 USD study only if
   research asks later.

Placements:
- S-1 → MG-1037, plus S-7's SMF cases G09, G10, G14 and G17 as byte fixtures.
- S-3 → MG-1045.
- S-4 → MG-1049 (the key check) and MG-1050 (range, density, program and bar count). The chord-at-bar check is
  dropped.
- S-5 → MG-1047 (exact McNemar).
- S-8 → MG-1044, cross-referenced with MG-1078.
- S-6, S-9 and S-11 stay with research.
- The pilot items are pulled forward.
