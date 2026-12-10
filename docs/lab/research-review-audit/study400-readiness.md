# 400 USD study: readiness tracker up to the paid pilot and the protocol freeze (P06)

Status: research tracker, 2026-12-09. It lists every prerequisite that must be met before the study's protocol
freeze (P06) and its paid pilot. It allocates no MG id, edits no plan or ledger and registers nothing. No run output
was read. out/, the holdout, its backup and MidiGenesis-out were not opened or searched.

## Pins and sources

| Source | Where | Pin |
|---|---|---|
| Findings backlog (12 "Yes" blockers, section 10 placements) | [../paper/findings-backlog.md](../paper/findings-backlog.md) | research/paper 7d09de9ae |
| Candidate studies (S-items, pre-pilot list, budget fit) | [../paper/candidate-studies.md](../paper/candidate-studies.md) | same |
| REV-10 Round 8 handoff (S-1..S-12, owner placements) | [rev10-round8-handoff.md](rev10-round8-handoff.md) | same |
| S-6 golden cases | [s6-golden-cases.md](s6-golden-cases.md) | same |
| S-9 and S-11 protocol clauses | [s9-s11-protocol-clauses.md](s9-s11-protocol-clauses.md) | same |
| G21d key profile check | [g21d-key-profile.md](g21d-key-profile.md) | same |
| REV-14 register and protocol draft (owner's 11 questions, section 17) | [rev14-candidate-studies.md](rev14-candidate-studies.md), [rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) | same |
| X06 research closeout checklist | [x06-research-closeout-checklist.md](x06-research-closeout-checklist.md) | same |
| Round 8 plan (waves, groups, dependencies; cited "r8plan") | `docs/lab/engineering/rounds/round8/round8-plan.md` on origin/round8/integ | c4b46f8aa |
| Round 8 master plan section 7.3 (P01-P12, A5 native pilot; cited "master") | `docs/lab/engineering/rounds/round8/round8-master-plan.md` on origin/round8/refactor | 73926b254 |

## How to read this

- **State.** *done*: met and committed. *placed*: an owner-approved MG row covers it; not yet built or passed.
  *open*: nobody has met it yet (research work, or engineering work with no row). *owner decision*: waits on the owner
  (or the P08 reviewer where stated).
- **Needed by.** The earliest stage that needs it. *A5*: the free native pilot on the nine-brief dev panel, before
  registration (master 7.3). *P03..P08*: the master plan's research gates. *P06*: protocol freeze with the exact
  method and analysis version. *Pilot*: the paid pilot on 10 research-written dev briefs (REV-14 section 14, stage 2),
  which comes after P06, P07 and P08.
- **Order of the stages.** P06 freezes the method; P07 is the qualified release and the zero-send rehearsal; P08 is
  the independent reviewer and the owner's separate activation of the budget. The REV-14 draft registers the protocol
  with the release SHA (section 15), so the release SHA is filled at P07, before the sealed set is opened.
- Ids: E = engineering, R = research, J = joint, O = owner, C = conditional or not blocking.

## Finding about the plan file

MG-1102..MG-1108 are owner-approved (handoff, owner section; backlog section 10), but `round8-plan.md` at c4b46f8aa
ends at MG-1101. `git grep "MG-110[2-8]" origin/round8/integ` finds nothing. The amendment notes that put the S-items
into MG-1037, MG-1044, MG-1045, MG-1047, MG-1049 and MG-1050 are not in the plan either. Row E15 tracks this.

## 1. Prerequisite table

### 1.1 Engineering

| Id | What | Owner | Round 8 wave, group | State | Acceptance test | Needed by |
|---|---|---|---|---|---|---|
| E01 | S-1, FB-001: O1 note-tuple layer on `mg_oracle_smf` (480 PPQ integer scaling with defect flag, FIFO pairing, unclosed notes flagged, region by onset, channel not in tuple, `--tuples` mode), plus SMF byte fixtures G09, G10, G14, G17 | engineering | MG-1037, wave 2, G9 (deps MG-1018, MG-1023) | placed | T1-T8 give the written tuples; the nine planted corrupt files still fail; `governance.r6_oracle_smf_parity` stays 23/23. Track id follows ruling R-T2 (track name, not chunk index; see R01) | A5 |
| E02 | S-2 + S-7, FB-002: O2/O3 lock and edit-cost oracle (L, O, P, D_lock, R_scope, E, E_max, acceptable), cases G01-G22 pinned by sha256, mutation log | engineering | MG-1102, wave 2, G11 after MG-1037 (not yet in plan) | placed | Every case reproduced on both sides; every perturbed run fails and names the field; `governance.oracle_independence` lists the target; fixture manifest sha256 equals the S-6 hand-off hash | A5 |
| E03 | S-3, FB-003: product-side P, D_lock, E and round trip in the kit verify step; field-by-field compare with the oracle | engineering | MG-1045, wave 2, G10 (deps MG-1037, MG-1044; MG-1047 by later-id order) | placed | Reproduces every E01/E02 value; round trip 24/24 tuples equal; a planted D_lock off by one on G02 gives exactly one mismatch | A5 |
| E04 | S-4 key part, FB-004: O5 key and mode by a third documented profile (or the weaker R2 case, stated) | engineering | MG-1049, wave 2, G11 (dep MG-1047) | placed | K1-K5 (G21a-G21d) give the expected keys per profile; the check fails on every pilot base song; an empty or flat song gives "undefined", never C major (FB-068 matching case) | Pilot |
| E05 | S-4 counting part, FB-004: range, notes per bar, GM program, bar count by counting on O1 tuples. Chord-at-bar check dropped | engineering | MG-1050, wave 2, G11 (deps MG-1015, MG-1049) | placed | R1 range [60, 72]; D1 4.0 notes per bar; PR1 program 33; B1 bar count 8; each check fails on every pilot base song | Pilot |
| E06 | S-5, FB-005: exact McNemar in `mg_oracle_stats`, with the independence extensions | engineering | MG-1047, wave 2, G11 (deps MG-1015, MG-1026) | placed | b=8, c=1 two-sided p = 0.0390625, one-sided 0.01953125; b=6, c=0 p = 0.03125; b=c=5 p = 1; b=-1 refused. The spec must name McNemar | P06 |
| E07 | S-8, FB-006 (+FB-015): per-attempt fidelity fields (lock-table hash, request-template hash, endpoint host, provider calls, base and output hashes, requested, pinned and served model, and the S9-2 list) and a rules-file checker; `index.csv` re-check | engineering | MG-1044, wave 2, G10 (deps MG-1025, MG-1043); served model cross-checked with MG-1078 | placed | The ten planted records of handoff section 9 give their verdicts; one more planted record per new S9 code (nine codes); a failure never removes a cell from ITT; a changed and a missing indexed file are reported by path | Pilot |
| E08 | FB-011: seeded, interleaved arm order per brief, recorded and enforced | engineering | MG-1043 (bench mode) and MG-1044 (planted swap), wave 2, G10 | placed | For a fixed master seed the recorded order equals the precomputed permutation; a planted swapped order fails the fidelity checker (`seed_mismatch`) | Pilot |
| E09 | S-10, FB-007: 0 USD control generator, N1-N4 and P1-P3 | engineering | MG-1103 (not yet in plan), after MG-1102; N1 and N3 first; P1 after MG-1059 (wave 3) | placed | On the 20-lock dev brief: N1 P = 20/20, D_lock 0, E 12; N3 k = 1, 2, 5 gives P = 19/20, 18/20, 15/20 and D_lock 2, 4, 10; N4 3 of 3 checks fail; P1 D_lock 0; P2 E 0; N2 P < 1 at the pre-written value; both sides agree | A5 (N1, N3, P1); Pilot (all) |
| E10 | Scoped regeneration with locks (feeds control P1 and arm E0) | engineering | MG-1059, wave 3, G14 (deps MG-1010, MG-1030, MG-1038, MG-1054) | placed | R8F14-AC01, AC02, AC03, AC05; P1 gives D_lock = 0 on every dev brief | A5 |
| E11 | FB-068: an undefined key verdict is never "met"; modal tonic checked | engineering | MG-1054, wave 3, G13 (deps MG-1010, MG-1018, MG-1023, MG-1032, MG-1037) | placed | An empty song with a C major target gives `key_met` null; R8F13-AC01..AC06 | Pilot |
| E12 | FB-012: real dry-run for `real_validation fullsong` with a transport spy, and the `mg.auth/1` authorization record | engineering | MG-1078, wave 4, G18, starts at X06 | placed | A dry-run counts 0 sends on the spy; R8F39-AC01, AC04 | P07 |
| E13 | Paid safety for the 400 USD hard cap: cumulative share cap, durable reserve, no resend of uncertain requests, deadlines (master 7.3 budget paragraph; S9-6 e) | engineering | MG-1079, wave 4, G18, starts at X06 (dep MG-1078) | placed | R8F39-AC02, AC03, AC05 | Pilot |
| E14 | Qualified release and final readiness with the research protocol handoff | engineering | MG-1097 and MG-1098, wave 5, G22 (MG-1098 starts at X06) | placed | R8F41-AC01..AC06, R8F42-AC05, R8F45-AC04 (MG-1097); R8F45-AC01, AC02, AC06, R8F42-AC03 (MG-1098) | P07 |
| E15 | Plan entries for MG-1102..MG-1108 on round8/integ, and amendment notes that name the S-items in MG-1037 (tuple, PPQ, region, unclosed-note rules), MG-1044 (S-8 fields, FB-011 swap, FB-015), MG-1045 (P, D_lock, E fields), MG-1047 (McNemar), MG-1049 (third profile, FB-068 case), MG-1050 (counting checks) | engineering (lead) | round8/integ plan | open | `round8-plan.md` lists MG-1102..MG-1108 with groups and dependencies; each of the six amended scopes names its S-item; `mg_ledger validate` passes on round8/integ | Before each feature's specify step (so A5) |

### 1.2 Joint

| Id | What | Owner | Round 8 wave, group | State | Acceptance test | Needed by |
|---|---|---|---|---|---|---|
| J01 | X06 closeout (XR-01..XR-26). Round 8 merges into main only after it, and MG-1078, MG-1079 and MG-1098 start at X06 | owner (sign-off); research and PM (separate verdicts) | gate X06 | open | XR-26: research and PM verdicts on named commits; the owner's sign-off quoted with its time | P07 (the qualified release needs Round 8 on main) |

### 1.3 Research

| Id | What | Owner | Round 8 wave, group | State | Acceptance test | Needed by |
|---|---|---|---|---|---|---|
| R01 | S-6, FB-009: finish the golden-case file. Put G21d in as a computed case (AS D minor, KK D major, Temperley tie, label "computed, no published example"); confirm G22's E against G01's R_scope; second hand pass on at least 5 cases; pin the file by sha256 and hand it over | research | none (feeds MG-1037, MG-1102, MG-1049) | open (file written; four steps left) | Every case has a derivation line; the second pass agrees on every sampled value; G10 at 384 PPQ; G08 with P = 1/2; the file sha256 is recorded in the hand-off | A5 (before E01, E02, E04 implement) |
| R02 | R7 spec reviews, one per oracle target, dated before its implement step (S11-2): MG-1037 tuple layer, MG-1102, MG-1049, MG-1050, MG-1047, MG-1103. Includes the conflict between handoff S-1 item 1 ("track index") and ruling R-T2 (track name) | research | none | open | One dated review note per target, earlier than the target's implement commit; each names the R2 case and states that the author did not read the product function | A5 |
| R03 | S-10 research part: expected values per dev brief for N1-N4 and P1, written before the generator runs; hand-made acceptable edits (P2) for 10 briefs | research | none (feeds MG-1103) | open | Expected-value file committed before the first generator run; P2 notes for 10 briefs; the generator's output equals the file | A5 (N1, N3, P1); Pilot (rest) |
| R04 | Dev briefs: the nine-brief panel for the A5 native pilot (master 7.3) and the 10 research-written pilot briefs (REV-14 section 14). Never from the withheld set | research | none | open | Both sets committed with hashes; each brief has a lock set with at least 16 locked notes and 2-4 closed scope checks; neither overlaps the RC1 prompts | A5 |
| R05 | Design reconciliation memo for the owner: REV-14 arms (S, W, S-nolock, R0, E0, Q) against master 7.3 (B, C, A, optional D); paid pilot against the free A5 pilot; the S9-5 mechanism map for the chosen arms | research | none | open | One memo with the options, costs and a recommendation, sent through the PM; the chosen arms map to mechanisms M1-M6 | P03 (before A5) |
| R06 | A5 analysis: brief-level discordance and its interval on the nine-brief panel; choose the primary before the protocol (master 7.3 options 1-3) | research (engineering runs the 0 USD pilot) | none | open | A dated note with the discordance estimate, interval and the chosen primary, earlier than any fresh evaluation brief is opened | P06 |
| R07 | P01: RC1 design rationale in the candidate register (XR-21): RC1 cost per cell, rejected designs, gaps; never pooled | research | none | open (draft register exists) | XR-21 acceptance: every candidate has a cost-per-unit figure from RC1 or "no RC1 measure"; no RC1 outcome used as confirmatory | P04 |
| R08 | P02: primary literature, closest alternatives and bounded novelty for the chosen design | research | none | open | A short section in the protocol citing only register entries; each novelty claim has a closest alternative named | P06 |
| R09 | P04: cost and power plan. Final-n rule, worst-case reservation per block, pilot stop rule, RC1 cost inputs as sensitivity | research | none | open (draft in REV-14 sections 12-13) | Every arm fits its worst case or runs in blocks that each fit; the total with pilot, replicates and reserve is at most 400 USD; MDE stated at the minimum n | P06 |
| R10 | S-9 and S-11 protocol clauses, FB-010 (fidelity rules per mechanism, oracle-product agreement, "measurement not agreed", S11-19..22) | research | none | done (1daa3f7c2) | 39 testable clauses, each with a Record line; pasted into the protocol at R12 | P06 |
| R11 | Confirm the four S-6 rulings at P04 (track id by name, locked program change, invalid or missing output, empty lock set: S11-19..S11-22) | research | none | open (provisional since 2026-12-09) | A dated ruling note; if a ruling changes, the cited case values change before E02 pins the fixtures | Before E02 pins fixtures (A5) |
| R12 | P06 protocol assembly: apply the 13 Part-3 edits to the REV-14 draft; write in the owner's answers; fill every `<P06>` value (empty lock-table hash, W and S template hashes, rules-file sha256, S-6 file and S-7 manifest sha256, oracle target source commits); master-seed method; file location per XR-04 decision 6 | research | none | open | No `<P06>` placeholder left; every S9 and S11 clause present; the analysis version names the MG-1047 and MG-1102 commits; the protocol sha256 recorded | P06 |
| R13 | S11-7 readiness note before the first paid call: gates A (goldens and controls), B (mutation log) and C (`governance.oracle_independence`) on the release SHA | research | none | open | Note holds the sha256 of the three gate logs and is dated before the first wire-log line of the study | Pilot |
| R14 | P05 support: the one-page author template, the closed scope-check list and the overlap-audit method (REV-14 section 9) for the custodian | research | none | open | Template and method committed; the custodian confirms receipt; research sees counts and hashes only | P05 |

### 1.4 Owner decisions

| Id | What | Owner | Round 8 wave, group | State | Acceptance test | Needed by |
|---|---|---|---|---|---|---|
| O01 | Owner question 1: P and E as co-primaries, or E alone | owner | none | owner decision | Recorded answer with time, relayed by the PM | P06 |
| O02 | Owner question 2: W route, one-shot whole-song plan or the `aisong` route | owner | none | owner decision | Same | P03 |
| O03 | Owner question 3: who writes the withheld briefs and who is custodian | owner | none | owner decision | Same; names a custodian outside engineering and research, or states the exception | P05 |
| O04 | Owner question 4: n = 100 (range 60-150 by the final-n rule) and an 80 USD reserve | owner | none | owner decision | Same | P04 |
| O05 | Owner question 5: keep the S-nolock arm (CS-2) or drop it to raise n | owner | none | owner decision | Same | P03 |
| O06 | Owner question 6: model and effort (newest Opus at registration, effort medium) | owner | none | owner decision | Same; the pinned model id is written in the protocol | P06 |
| O07 | Owner question 7: listening volunteers, consent text, owner ratings shown apart | owner | none | owner decision | Same | P06 |
| O08 | Owner question 8: private timestamped commit or a public registry | owner | none | owner decision | Same | P06 |
| O09 | Owner question 9: the independent research and statistical reviewer (P08) | owner | none | owner decision | Same; reviewer named | P06 (P08 approves before any output) |
| O10 | Owner question 10: may the custodian read the RC1 holdout prompts for the overlap audit | owner | none | owner decision | Same; if no, the gap is stated in the protocol | P05 |
| O11 | Owner question 11: scope kinds (track, section, region; chord-only stratum or not) | owner | none | owner decision | Same | P03 |
| O12 | FB-008, S11-18: primary analysis on oracle values (research recommends) or product values | owner or P08 reviewer | none | owner decision | Decision row in the protocol with decider, date and option | P06 |
| O13 | Study design: REV-14 paid S vs W, or master 7.3 native B vs C with optional paid D; which pilot comes first | owner | none | owner decision | Recorded choice with time; R05's arm-to-mechanism map filled for it | P03 (before A5) |
| O14 | Use of the about 161 USD headroom: raise CS-1's n, or fund one second paid study (CS-3, CS-5 or CS-6) | owner | none | owner decision | Recorded choice; a second study gets its own Holm family and pilot stop | P04 |
| O15 | XR-04 decision 6: the protocol as its own frozen file or a frozen section of `candidate-studies.md` | owner | none | owner decision | Recorded in the lab-consolidation map, owner's words with time | P06 |
| O16 | Secondary Holm family also under "measurement not agreed" (S11 part 4, question 3; research recommends yes) | P08 reviewer or owner | none | owner decision | Decision row in the protocol | P06 |
| O17 | P08: separate owner activation of the 400 USD budget and keys for the study window | owner | none | owner decision | Owner's activation quoted with time, after the P08 review and before the first paid call | Pilot |

Settled owner decision kept for the record: **S-12**, chord symbols. Option B (owner, 2026-12-09, "No, not checked
(Recommended)"): no export change, and the locked-chord count stays product-only, labelled "not independently
checked". State: done.

### 1.5 Conditional, release-only and not-blocking items (for completeness)

| Id | What | Owner | Round 8 wave, group | State | Blocks | Acceptance test |
|---|---|---|---|---|---|---|
| C01 | FB-031: third key profile `as`. Research found the 24 weights equal to Albrecht-Shanahan (2013) in two independent reproductions (06a54d5ad). Marking it verified is engineering's call; choosing the strong or the weaker R2 case is the owner's | research (done part); engineering; owner | MG-1049, wave 2, G11 | owner decision (research check done) | Cond.: only if the protocol needs the strong R2 case | G21d reproduces per profile; or the protocol states the weaker R2 case |
| C02 | MG-1106: independent port of the baseline metrics. Research rules and goldens are done (3c4062bd6: 73 goldens, 73 planted rows; PM fixed it as the specify input, 7d09de9ae). D5 and D6 go to MG-1054 with the MG-1049 oracle case | engineering | MG-1106, G11 (not yet in plan) | placed (research input done) | Cond.: only if CS-8 or a second study scores baseline metrics. CS-1 primaries do not | Port reproduces the 73 goldens; every planted row is caught; R1-R7 met |
| C03 | FB-027: which metric-validity gaps the study covers (CS-8 scope) | owner | none | owner decision | No (CS-1 scores notes through the oracle) | The register states in or out per gap |
| C04 | CS-4 plans written by grammar (0 USD) or by an LLM (about 24-36 USD) | owner | none | owner decision | Only if CS-4 runs | Recorded choice |
| C05 | Extra engineering for a second study: direct-notes arm and validator (CS-3), fault-planting harness (CS-6, CS-8), best-of-N at equal budget (CS-5) | engineering | no row | open | Only if O14 picks a second study | Per candidate, defined at activation |
| C06 | MG-1104: distinct composite names, old name refused, planted gaming case (FB-069) | engineering | MG-1104 (group not yet in plan) | placed | No | Old name refused with a pointer; planted gaming case flagged |
| C07 | MG-1105: unknown units reported; energy_arc_fit and role_separation undefined after SMF (FB-025) | engineering | MG-1105 (group not yet in plan) | placed | No | Energy-arc metrics return unknown on a re-imported file |
| C08 | MG-1107: one melody-line rule (FB-024) | engineering | MG-1107 (group not yet in plan) | placed | No | All metric families read the same line |
| C09 | MG-1108: viaMgl keeps the declared mode (FB-028) | engineering | MG-1108, after X06 | placed | No | `cli.r6_lab_arm_minor_mode` passes |
| C10 | MG-1058: accent_alignment velocity declaration and relation check (FB-022, FB-023) | engineering | MG-1058, wave 3, G13 | placed | No | At least 90% of X6 pieces within 0.05, or declared velocity-dependent |
| C11 | MG-1012: byte-reproducible build, and FB-014 record fields (whole release folder, Qt version) | engineering | MG-1012, wave 1, G3 | placed | No (fallback: hash and keep the bin-root) | Two clean builds give an equal release manifest; "qt" reads the version |
| C12 | FB-016: independent-host reproduction of the study build | engineering | MG-1097, wave 5, G22 | placed | No (it limits the claim; P10) | Second host reproduces integer outputs and decisions |
| C13 | MG-1101: final turn without tools at the tool-loop limit (FB-018) | engineering | MG-1101, wave 4, G18 | placed | No (study arms use no tool loop) | MG-1101 tests (1)-(5) |
| C14 | FB-033, FB-034, FB-017: xml.xsd W3C notice, qt-docs note, remaining C math calls | engineering | MG-1094, wave 4, G21 | placed | Release (FB-033, FB-034); No (FB-017) | `SOURCE.md` carries the W3C line; README in qt-docs; no C-library transcendental call outside the portable module |
| C15 | FB-035: anonymise the owner's handle if the study is submitted double-blind | owner | none | owner decision | Release | Choice recorded in the release plan |
| C16 | FB-036: rewrite machine paths in the package | research | none | open | Release | 0 `C:/GIT/...` lines in the package |

## 2. Research-owned items in order, with effort

Order follows dependencies. Effort is research hours, about.

| Step | Id | Item | Waits on | Effort |
|---|---|---|---|---|
| 1 | R11 | Confirm the four S-6 rulings (S11-19..22) | nothing | 0.5 h |
| 2 | R01 | Finish the S-6 case file (G21d in, G22 confirmed, second pass on 5+ cases, sha256 pin, hand-off) | R11 | 2.5 h |
| 3 | R02 | R7 spec reviews, one per oracle target, before each implement (six targets) | R01; E15 for the scopes | 3 h |
| 4 | R03 | Control expected values per dev brief; P2 edits for 10 briefs | R04 dev briefs | 2 h |
| 5 | R05 | Design reconciliation memo (REV-14 vs master 7.3, pilots, mechanism map) | nothing | 3 h |
| 6 | R04 | Nine-brief A5 panel and the 10 pilot briefs | R05 (arms), O11 (scope kinds) | 3 h |
| 7 | R14 | Author template, closed scope-check list, overlap-audit method for the custodian | O03, O10 | 1.5 h |
| 8 | R08 | P02 literature and bounded novelty | O13 | 3 h |
| 9 | R07 | P01 RC1 rationale in the register (XR-21) | RC1 closeout XR-16, XR-17 | 2 h |
| 10 | R06 | A5 analysis and choice of primary | E01-E03, E09 (N1, N3, P1), E10; the 0 USD pilot run | 4 h |
| 11 | R09 | P04 cost and power plan | R07, R06, O04, O05, O14 | 2 h |
| 12 | R12 | P06 protocol assembly (13 edits, owner answers, every `<P06>` value) | R06, R08, R09, R10, R11; E06, E07; O01-O16 | 4 h |
| 13 | R13 | S11-7 gates A, B, C readiness note | E01-E14 on the release SHA; P07 | 1 h |
| | | **Total** | | **about 31.5 h** |

R10 (S-9 and S-11 clauses) is done. X06 research work (XR-01..XR-26) runs beside these steps and is tracked in
[x06-research-closeout-checklist.md](x06-research-closeout-checklist.md); it is not counted here.

## 3. Owner decisions still open

Through the PM, owner's words with time:
- **Before A5 (P03):** O13 study design and pilot order; O02 W route; O05 S-nolock arm; O11 scope kinds.
- **Before P04 and P05:** O03 brief authors and custodian; O10 custodian access to RC1 holdout prompts; O04 n and
  reserve; O14 headroom use.
- **Before P06:** O01 single or co-primary; O06 model and effort; O07 listening; O08 registration venue; O09 the P08
  reviewer; O12 oracle or product values as primary (owner or P08); O15 protocol file location; O16 secondary Holm
  rule (P08 or owner).
- **Before the paid pilot:** O17 owner activation of the budget at P08.
- **Conditional:** C01 strong or weaker R2 key case; C03 metric-validity scope; C04 CS-4 plan source; C15
  anonymisation (release only).

O03 has the longest lead time: volunteers must write about 130 briefs, and the custodian must audit and seal them
before P06.

## 4. Critical path to P06 and the paid pilot

1. **Research first (now, 0 USD).** R11 → R01 → R02. The oracle specs cannot be reviewed, and the fixtures cannot be
   pinned, until the rulings and the case file are fixed. In parallel, E15: the lead puts MG-1102..MG-1108 and the
   six amendment notes into `round8-plan.md` on round8/integ.
2. **Owner design choice.** O13 (with O02, O05, O11) after the R05 memo. It fixes the arms, so R04, R03 and the A5
   pilot depend on it.
3. **Wave 2 oracles and kit (Round 8 branches).** MG-1037 (G9) → MG-1102 and MG-1047 → MG-1049 → MG-1050 (G11);
   MG-1042 → MG-1043 → MG-1044 → MG-1045 (G10). MG-1103 N1 and N3 after MG-1102.
4. **Wave 3.** MG-1054 (G13, needs MG-1037) → MG-1059 (G14, needs MG-1038 and MG-1054) → MG-1103 control P1. This
   is the longest engineering chain to A5.
5. **A5 native pilot (0 USD) → R06.** The primary is chosen here, before any fresh brief is used.
6. **P04 and P05 in parallel.** R07 (needs the RC1 closeout) and R09; the custodian collects, audits and seals the
   withheld set (O03, O10, R14).
7. **P06.** R12 assembles and freezes the protocol. It needs every owner answer O01-O16, MG-1047 landed for the
   analysis version, and the MG-1044 checker for the rules-file hash.
8. **After P06, before the paid pilot.** X06 sign-off (J01) → Round 8 merges into main → MG-1078 and MG-1079 (G18) →
   qualified release MG-1097 → MG-1098 (P07, zero-send rehearsal) → P08 reviewer and owner activation (O09, O17) →
   R13 readiness note → paid pilot.

The binding items are: the research steps R11, R01 and R02 at the head (they gate MG-1037 and MG-1102); the
engineering chain MG-1037 → MG-1054 → MG-1059 → MG-1103 P1 → A5; the custodian and the sealed set (O03); and, for the
paid pilot only, X06 followed by wave 4 and the wave 5 qualified release.

## 5. Counts

Main table (sections 1.1-1.4 plus S-12): 48 prerequisites.

| State | Count | Ids |
|---|---|---|
| done | 2 | R10, S-12 |
| placed | 14 | E01-E14 |
| open | 15 | E15, J01, R01-R09, R11-R14 |
| owner decision | 17 | O01-O17 |

Conditional, release-only and not-blocking (section 1.5): 16 items. Placed 10 (C02, C06-C14), owner decision 4 (C01,
C03, C04, C15), open 2 (C05, C16).
