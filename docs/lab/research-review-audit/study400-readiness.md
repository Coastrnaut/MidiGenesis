# 400 USD study: readiness tracker up to the paid pilot and the protocol freeze (P06)

Status: research tracker, 2026-12-09, rev 2026-12-09e (synced to the exploratory design rev c and the protocol draft
rev 2026-12-09g, which fold in the new-study proposals NS-10, NS-13 and NS-15 adopted as research rulings; earlier rev
2026-12-09d synced to the exploratory design rev b, 6f54dedb2, sections 8.1-8.2, after the owner's O18 answer
"Exploratory, dev briefs"; earlier rev 2026-12-09c synced to the protocol draft
rev 2026-12-09f and the owner's answers to owner packet 1; rev 2026-12-09b synced to protocol rev 2026-12-09d). It lists every prerequisite that must be met before the study's protocol freeze (P06) and its paid
pilot. It allocates no MG id, edits no plan or ledger and registers nothing. No run output was read. out/, the
holdout, its backup and MidiGenesis-out were not opened or searched. Old values are in the change log at the end.

## Pins and sources

| Source | Where | Pin |
|---|---|---|
| Protocol draft (rev 2026-12-09g; section 17 open questions and O-slots) | [rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) | research/paper, this commit (rev 2026-12-09d was d565f3770) |
| Exploratory design rev c (sections 8.1-8.2 hand-off and readiness proposals; section 11 owner questions 1-2); rev b was 6f54dedb2 | [study400-exploratory-design.md](study400-exploratory-design.md) | research/paper, this commit |
| New-study proposals: NS-10-1..9 (section 6.5), NS-13-1..7 (section 4.3), NS-15-1..5 (section N5); paper-text recheck W1-W5 | [rev10-fidelity-and-oracles.md](rev10-fidelity-and-oracles.md), [rev13-status-2026-12-09.md](rev13-status-2026-12-09.md), [rev15-artifact-manifest.md](rev15-artifact-manifest.md), [rev17-tonight-recheck.md](rev17-tonight-recheck.md) | research/paper e1a3f60dc |
| Brief authoring kit (A15 and checklist items 1 and 9 changed, NS-15-1) | [r14-brief-authoring.md](r14-brief-authoring.md) | research/paper, this commit |
| Owner packet 1 and the brief-source options (rev 2026-12-09b; owner questions Q1-Q3) | [study400-owner-packet-1.md](study400-owner-packet-1.md), [study400-brief-source-options.md](study400-brief-source-options.md) | research/paper 69a70833e (brief-source options) |
| Sealed funding rule T1-T6 and amendments 001-004 | [study400-funding-triggers.md](study400-funding-triggers.md), amendments 001-004 beside it | aa9786350; 35c4038c3, cee7b2dd0, d85fcbb1f, 1bda1bbfc |
| Round 8 hand-off for the study (MG-1044, MG-1079, MG-1109) | [round8-amendments-study400.md](round8-amendments-study400.md) | f28633904 |
| Brief overlap-audit rules and their red team | [r14-audit-rules.md](r14-audit-rules.md), [r14-audit-rules-redteam.md](r14-audit-rules-redteam.md) | 85b29e809, 33c796aff |
| Findings backlog, candidate studies | [../paper/findings-backlog.md](../paper/findings-backlog.md), [../paper/candidate-studies.md](../paper/candidate-studies.md) | research/paper d565f3770 |
| REV-10 hand-off, S-6 golden cases and second pass, S-9/S-11 clauses, G21d | [rev10-round8-handoff.md](rev10-round8-handoff.md), [s6-golden-cases.md](s6-golden-cases.md), [goldens-second-pass.md](goldens-second-pass.md), [s9-s11-protocol-clauses.md](s9-s11-protocol-clauses.md), [g21d-key-profile.md](g21d-key-profile.md) | same |
| X06 research closeout checklist (XC-01..XC-31) | [x06-research-closeout-checklist.md](x06-research-closeout-checklist.md) | c15a9d7a1 |
| Round 8 plan (cited "r8plan") | `docs/lab/engineering/rounds/round8/round8-plan.md` on origin/round8/integ | 4269488b7 |
| Round 8 fold register (scope folds before specify) | `docs/lab/engineering/rounds/round8/planning/fold-register.md` on origin/round8/integ | 1334e4b3b |
| Round 8 master plan section 7.3 (cited "master") | `docs/lab/engineering/rounds/round8/round8-master-plan.md` on origin/round8/refactor | 73926b254 |

## How to read this

- **State.** *done*: met, with the commit that met it. *placed*: an owner-approved MG row covers it; not yet built or
  passed (engineering acts). *open*: not met yet; the row says who acts and what blocks it. *owner decision*: waits on
  the owner (or the P08 reviewer where stated). *dropped*: no longer needed under the exploratory design (rev b); the
  row stays, with a dated note, and is not deleted. Nothing is marked done without a commit.
- **Needed by.** The earliest stage that needs it. *A5*: the free native pilot on the nine-brief dev panel, before
  registration (master 7.3). *P03..P08*: the master plan's research gates. *P06*: protocol freeze. *Pilot*: the paid
  pilot, option (f) of amendment 002: 10 research-written dev briefs x S, W, S-nolock and D, plus the T3 retest, up
  to 28 USD (amendment 001), after X06 and after O17.
- **Order of events** (protocol section 14): A5 and T6 first; registration, P06, P07; owner activation at P08 (O17);
  paid pilot; one decision moment where T1-T6 set whether F2 runs, with or without S-nolock and D, and the final n.
- Ids: E = engineering, R = research, J = joint, O = owner, C = conditional or not blocking.

## Findings about the plan and the draft

1. **Plan rows now exist** (was: the plan ended at MG-1101). `round8-plan.md` on origin/round8/integ lists MG-1102 and
   MG-1103 (3354ef107), MG-1104..MG-1108, MG-1109 (af6192b6e, fix 02e06122c) and MG-1110 (4269488b7). The S-item
   scopes for MG-1037, MG-1044, MG-1045, MG-1047, MG-1049 and MG-1050 are folded in the fold register (2c3ae8a3c),
   and the study hand-off is folded too (5c1c1828e). The plan entries themselves change only at the next amendment
   window. Row E15 tracks this.
2. **O15 is answered, but the protocol draft still lists it as open.** The owner's doc-cut answer "Accept all
   recommended" (523bef346) includes Q6: the 400 USD study protocol gets its own frozen file. That is XR-04 decision
   6, slot O15. Protocol section 17 (rev 2026-12-09d) still lists O15 under "Still open". Fix at the next protocol
   revision.
3. **G21d is not in the pinned S-6 file.** The fold register pins s6-golden-cases.md at 41942816c (sha256
   9fad50fa81aa470d30534d5d94f85d395de802cd299e9d40206251d6fb65ff6c). G21d still reads "Filled at R7". Its computed
   values are in g21d-key-profile.md. Adding them changes the pinned hash, so it must go as a specify amendment
   (as mg1106-amendment-001 did), not an edit in place. Row R01.

## 1. Prerequisite table

### 1.1 Engineering

| Id | What | Owner | Round 8 wave, group | State | Acceptance test | Needed by |
|---|---|---|---|---|---|---|
| E01 | S-1, FB-001: O1 note-tuple layer on `mg_oracle_smf` (480 PPQ scaling with defect flag, FIFO pairing, unclosed notes flagged, region by onset, channel not in tuple, `--tuples` mode), plus SMF byte fixtures G09, G10, G14, G17 | engineering | MG-1037, wave 2, G9 (deps MG-1018, MG-1023); fold 2c3ae8a3c | placed | T1-T8 give the written tuples; the nine planted corrupt files still fail; `governance.r6_oracle_smf_parity` stays 23/23. Track id by track name (ruling R-T2; fold register) | A5 |
| E02 | S-2 + S-7, FB-002: O2/O3 lock and edit-cost oracle, cases G01-G22 pinned by sha256, mutation log. Plus FB-078: a blind pair-count mode for T3 (prints only the discordant count and n_pairs) | engineering | MG-1102, wave 2, G11 after MG-1037 (plan 3354ef107; FB-078 fold 9a9ae1319) | placed | Every case reproduced on both sides; every perturbed run fails and names the field; `governance.oracle_independence` lists the target; fixture sha256 equals the pin 9fad50fa...; planted test: no per-brief field printed in pair-count mode | A5 (T3 mode: Pilot) |
| E03 | S-3, FB-003: product-side P, D_lock, E and round trip in the kit verify step | engineering | MG-1045, wave 2, G10 | placed | Reproduces every E01/E02 value; round trip 24/24 tuples equal; a planted D_lock off by one on G02 gives exactly one mismatch | A5 |
| E04 | S-4 key part, FB-004: O5 key and mode by a third profile (or the weaker R2 case) | engineering | MG-1049, wave 2, G11 | placed | K1-K5 (G21a-G21d) give the expected keys per profile; an empty song gives "undefined", never C major | Pilot |
| E05 | S-4 counting part, FB-004: range, notes per bar, GM program, bar count on O1 tuples | engineering | MG-1050, wave 2, G11; FB-075 register check at specify (9a9ae1319) | placed | R1 range [60, 72]; D1 4.0 notes per bar; PR1 program 33; B1 bar count 8; each check fails on every pilot base song | Pilot |
| E06 | S-5, FB-005: exact McNemar in `mg_oracle_stats` | engineering | MG-1047, wave 2, G11 | placed | b=8, c=1 two-sided p = 0.0390625; b=6, c=0 p = 0.03125; b=c=5 p = 1; b=-1 refused. The spec names McNemar | P06 |
| E07 | S-8, FB-006, FB-015: per-attempt fidelity fields and the rules-file checker. Plus the study hand-off: a typed `refusal_code` (workspace code verbatim, never the MCP rename), a closed status set, checker codes `refusal_code_missing` and `field_missing` | engineering | MG-1044, wave 2, G10; hand-off folded 5c1c1828e, plan entry at the amendment window | placed | Ten planted records of handoff section 9 give their verdicts; one more per S9 code; the 9 mock tests of the hand-off; a failure never removes a cell from ITT | Pilot (T4 needs `refusal_code`) |
| E08 | FB-011: seeded, interleaved arm order per brief, recorded and enforced | engineering | MG-1043 and MG-1044, wave 2, G10 | placed. Research ruling NS-10-5 (2026-12-09), proposal to engineering through the PM: the checker derives the order from the design's order seed, sha256("mg.study400.order/1" \|\| main-list sha256), not a beacon or dice value (protocol rev 2026-12-09g section 8) | Recorded order equals the order precomputed from the frozen list hash; a planted swap fails (`seed_mismatch`) | Pilot |
| E09 | S-10, FB-007: 0 USD control generator, N1-N4 and P1-P3 | engineering | MG-1103 (plan 3354ef107; deps MG-1045, MG-1050, MG-1059, MG-1102) | placed | Values of the REV-10 hand-off on the 20-lock dev brief; both sides agree | A5 (N1, N3, P1); Pilot (all) |
| E10 | Scoped regeneration with locks (control P1, arm E0). Plus FB-075: export writes each MGL track name as the SMF track-name event | engineering | MG-1059, wave 3, G14; FB-075 fold 9a9ae1319 | placed | R8F14-AC01, AC02, AC03, AC05; P1 gives D_lock = 0 on every dev brief; FB-075 tests | A5 |
| E11 | FB-068: an undefined key verdict is never "met"; modal tonic checked | engineering | MG-1054, wave 3, G13 | placed | Empty song with a C major target gives `key_met` null; R8F13-AC01..AC06 | Pilot |
| E12 | FB-012: real dry-run for `real_validation fullsong` with a transport spy; `mg.auth/1` record | engineering | MG-1078, wave 4, G18, starts at X06 | placed | A dry-run counts 0 sends on the spy; R8F39-AC01, AC04 | P07 (T5) |
| E13 | Paid safety for the 400 USD cap. Plus the study hand-off: a Qt-free budget profile (cap, shares, end date, opening balance, key labels, own ledger), byte-identical to the frozen behaviour when absent | engineering | MG-1079, wave 4, G18, starts at X06; hand-off folded 5c1c1828e | placed | R8F39-AC02, AC03, AC05; a request over the configured cap or after the configured end date is refused | Pilot (T5) |
| E14 | Qualified release and final readiness with the research protocol hand-off | engineering | MG-1097 and MG-1098, wave 5, G22 | placed | R8F41-AC01..AC06, R8F42-AC05, R8F45-AC04; R8F45-AC01, AC02, AC06, R8F42-AC03 | P07 |
| E15 | Plan entries for MG-1102..MG-1110, and the scope amendments to MG-1037, MG-1044, MG-1045, MG-1047, MG-1049, MG-1050, MG-1079 and MG-1109 | engineering (lead) | round8/integ plan | open (lead). Rows done (3354ef107, af6192b6e, 4269488b7); folds done (2c3ae8a3c, 5c1c1828e). Left: the plan entries take the folds at the amendment window; `mg_ledger validate` on round8/integ not checked by research | Each amended entry names its S-item or hand-off item; MG-1109's dependencies read MG-1043, 1044, 1078, 1079, 1080, 1081; `mg_ledger validate` passes | Before each feature's specify step (so A5) |
| E16 | Scoped paid request builder: S, W and S-nolock as modes of one builder, run from `mg_real_run`; writes `refusal_code` | engineering | MG-1109 (plan af6192b6e; deps to be amended per hand-off), starts at X06 | placed. Research ruling NS-10-4 (2026-12-09), proposal to engineering through the PM: one more pre-send check inside MG-1109 (about 1 h), beside the manifest-hash check of design 8.1 item 2 (a) | The 13 mock tests of the hand-off; W's first-request hash equals S's `scope_stripped_request_sha256`; the bench route byte-unchanged. Proposed: the T_S, T_W and S-nolock template sha256 equals the list-freeze commit's hash before each send; a planted changed template is refused before dispatch (`template_mismatch`); the normal path passes | Pilot (T5) |
| E17 | Brief overlap-audit tool: Qt-free `mg_evidence` command; reads the rules file by sha256; counts only, never brief text | engineering | MG-1110 (plan 4269488b7; dependency none) | placed. Its goldens come from r14-audit-rules.md section 8, which is under revision (R15). Research proposal (design rev b 8.1 item 1, 2026-12-09), to engineering through the PM; the lead decides at the amendment window: drop HMAC keying and the `rc1_holdout` class; add a per-brief flag report to research; check against the tuning sources, brief against brief, and against the A5 and pilot sets; pass its goldens before the list freeze. If it is not passed by A5, A5 may run, but the list is not frozen and research reads no A5 output until it passes | Passes the planted cases of the frozen rules file; counts in the freeze commit; a per-brief flag report to research (flag code, value, matched source class, matched item id); no brief text in either; list not frozen until it passes | The list freeze (R20), before A5 if ready (P03) |
| E18 | Stats oracle methods of design section 1.2 (NS-10-1): Newcombe hybrid score paired interval (method 10, no continuity correction); BCa bootstrap, index-based, with the percentile fallback below 20 non-zero differences; Hodges-Lehmann with the Wilcoxon-inverted interval from normal-approximation ranks, zeros kept; Wilcoxon with zeros dropped and with Pratt's handling. `mg_oracle_stats` and the product side in `mg_evidence` | engineering; research writes the hand values (R25) | MG-1047 or a new id (proposal; no id allocated) | open (proposal). New 2026-12-09, research ruling. Engineering proposal through the PM; the lead decides at the amendment window. Today `mg_oracle_stats` has exact Wilcoxon, rank-biserial r and Holm (stats.cpp:311-487); MG-1047 adds McNemar only. About 4 h engineering | Hand-computed goldens per method, including an all-ties case, 19 and 20 non-zero differences (the fallback edge) and a Hodges-Lehmann [0, 0] case; both sides agree; a planted wrong value is caught | P06 |
| E19 | Output path pattern in MidiGenesis-out (NS-15-5): rev15-artifact-manifest.md section N3, or a different one recorded once in the protocol | engineering (operator), PM | none | open. New 2026-12-09, research ruling; protocol rev 2026-12-09g section 7 | One pattern recorded before the first study output | Pilot |

### 1.2 Joint

| Id | What | Owner | Round 8 wave, group | State | Acceptance test | Needed by |
|---|---|---|---|---|---|---|
| J01 | X06 closeout (now XC-01..XC-31; sign-off is XC-29, old XR-26). Round 8 merges into main only after it; MG-1078, MG-1079, MG-1098 and MG-1109 start at X06; the paid pilot needs it | owner (sign-off); research and PM (separate verdicts) | gate X06 | open (owner, research, PM). Blocked by the RC1 runs and the XC items | XC-29: research and PM verdicts on named commits; the owner's sign-off quoted with its time | Pilot and P07 |

### 1.3 Research

| Id | What | Owner | Round 8 wave, group | State | Acceptance test | Needed by |
|---|---|---|---|---|---|---|
| R01 | S-6, FB-009: finish the golden-case file | research | none (feeds MG-1037, MG-1102, MG-1049) | open (research), one step left. Done: second pass (2150399d7), G22 confirmed (ruling A2, 2150399d7), G17 and G21 recheck (394183433), file pinned by sha256 in the fold register (41942816c). Left: G21d as a computed case, by specify amendment (finding 3) | Every case has a derivation line; G21d carries "computed, no published example"; the amendment sha256 is recorded in the fold register | A5 (before E04 implements) |
| R02 | R7 spec reviews, one per oracle target, dated before its implement step (S11-2): MG-1037, MG-1102, MG-1049, MG-1050, MG-1047, MG-1103 | research | none | open (research). Blocked by E15 (amended scopes) | One dated review note per target, earlier than its implement commit; each names the R2 case and states that the author did not read the product function | A5 |
| R03 | S-10 expected values per dev brief for N1-N4 and P1; hand-made P2 edits for 10 briefs | research | none (feeds MG-1103) | open (research). Blocked by R04 | Expected-value file committed before the first generator run; the generator's output equals it | A5 (N1, N3, P1); Pilot |
| R04 | Dev briefs: the nine-brief A5 panel and the 10 pilot briefs, in the R14 kit format (abff6b94a). Never from the withheld set | research | none | open (research). O11 answered (this commit), so no longer blocked by it. Research-written dev briefs are not affected by the O03 rejection | Both sets committed with hashes; each brief has at least 16 locked notes and 2-4 closed scope checks; no overlap with the RC1 prompts | A5 |
| R05 | Design reconciliation memo (REV-14 arms vs master 7.3; pilots; mechanism map) | research | none | done (394183433; mechanism map 297361a3a). O13 then answered | Memo sent through the PM; arms map to mechanisms | P03 |
| R06 | A5 analysis: brief-level discordance and its interval; choice of the F1 primary | research (engineering runs the 0 USD pilot) | none | open (research). Blocked by the A5 run (E01-E03, E09 N1/N3/P1, E10) and the list freeze (R20) | Dated note with estimate, interval and choice. The A5 note is dated after the list freeze commit; research reads no A5 output before that commit (design rev b 2.4) | P06 |
| R07 | P01: RC1 design rationale in the candidate register (XC-24, old XR-21) | research | none | open (research). Blocked by XC-13 and XC-14 (RC1 closeout); register updated at cabef1cf8 | Every candidate has an RC1 cost per unit or "no RC1 measure"; no RC1 outcome used as confirmatory | P04 |
| R08 | P02: literature, closest alternatives and bounded novelty | research | none | open (research). Done: prep (584b7a542), seven full reads (5afa9a1eb), protocol section 1.1 (03e08ce71). Left: the remaining listed works before P06 | Section cites only register entries; each novelty claim names its closest alternative | P06 |
| R09 | P04: cost and power plan | research | none | open (research). Done: sealed rule (aa9786350) and amendments 001-004 set n, reserve and arms by formula; T1 grid (ebbacb814); power re-simulation (f82e74039); protocol sections 12-13 (d565f3770). Left: P06 text with RC1 cost sensitivity, after R06 and R07 | Every arm fits its worst case or runs in blocks that fit; total at most 400 USD; MDE stated at the minimum n | P06 |
| R10 | S-9 and S-11 protocol clauses, FB-010 | research | none | done (1daa3f7c2) | 39 testable clauses, each with a Record line | P06 |
| R11 | Confirm the four S-6 rulings (S11-19..22), with the second-pass refinements A1 (program-changed locked track gives no tuples to O) and A2 (G22 fixture) | research | none | open (research). Provisional; A1 and A2 at 2150399d7 | Dated ruling note; any changed case value is changed by amendment before E02 pins fixtures | Before E02 pins fixtures (A5) |
| R12 | P06 protocol assembly: Part-3 edits, owner answers, every `<P06>` value, master-seed method, own frozen file (O15) | research | none | open (research). Draft at rev 2026-12-09g (this commit; NS-10-4..9, NS-13-1..7, NS-15-2 and NS-15-5 folded in; section 11's Holm text still to be replaced by the design's exploratory methods). Earlier draft rev 2026-12-09d (d565f3770). Blocked by R06, R08, R09, R11, R15; E06, E07; the open O-slots | No `<P06>` placeholder left; every S9 and S11 clause present; analysis version names the MG-1047 and MG-1102 commits; protocol sha256 recorded | P06 |
| R13 | S11-7 readiness note before the first paid call: gates A, B, C on the release SHA | research | none | open (research). Blocked by E01-E17 on the release SHA and P07 | Note holds the sha256 of the three gate logs, dated before the first wire-log line | Pilot |
| R14 | P05 support: author template, closed scope-check list, overlap-audit method for the custodian | research | none | dropped (2026-12-09, design rev b 8.2: no custodian; research is author and auditor). Kit done (abff6b94a, open points ff1444ba3) and kept for R04 and R20. Earlier state: open, blocked by R15, O18, O03 and O10 | Not needed. Earlier: template and method committed; the custodian confirms receipt; research sees counts and hashes only | - (earlier P05) |
| R15 | Overlap-audit rules file (r14-audit-rules.md): revise after the red team (2 blockers, 10 major, 11 minor) | research | none (feeds MG-1110 goldens) | open (research). Revision in progress. Under design rev b its section 6 loses the custodian roles, and sections 6.2-6.3 drop HMAC keying and the `rc1_holdout` class | Every red-team finding has a disposition; the rules sha256 is recorded in the list freeze commit (R20). Earlier: frozen when the custodian records its sha256 (B4) | Before MG-1110 pins its goldens, so before the list freeze (R20). Earlier: P05 (before the first tranche audit) |
| R16 | Corpus copy and fingerprints for OpenEWLD and Mutopia, under the owner's conditions | research | none (feeds MG-1110) | dropped (2026-12-09, design rev b 8.2: no THEME in main-list briefs, so the corpus check has nothing to compare). Revived only if research uses a THEME in a brief. Procedure kept (effb7789e, rulings D1-D4); nothing fetched | Not needed. Earlier: private gitignored copy, fingerprints only; per-piece licence, URL and sha256 logged for Mutopia; nothing committed or shared | - (earlier P05) |
| R17 | Round 8 hand-off for the study: MG-1044 typed `refusal_code`, MG-1079 budget profile, MG-1109 dependencies and input | research | none | done (f28633904; folded on round8/integ 5c1c1828e) | Each item has mock or offline tests and a placement | Before the amendment window |
| R18 | Sealed funding rule T1-T6 and amendments 001-004 | research (owner approvals) | none | done (aa9786350; 001 35c4038c3; 002 cee7b2dd0; 003 d85fcbb1f; 004 1bda1bbfc) | Decision table, allowed and forbidden inputs, planted cases; amendments sealed | P04 |
| R19 | Inclusion script: rules 1-4 (REV-14 section 6) at each brief's seed, offline (design rev b 2.3, 2.6, 8.1 item 3) | research, unless engineering confirms at MG-1045 specify that it goes in the kit verify step | MG-1045 (if engineering confirms), else none | open (research; owner to be named at MG-1045 specify). New 2026-12-09 | Offline; a per-brief log; the same result on two runs | The list freeze (R20), before A5 if ready; again at P07 (R21) |
| R20 | Main list: write, check and freeze at least 196 briefs (69 section, 69 region, 58 track) with the kit; no THEME; the A5, pilot and main sets disjoint (design rev b 2.1-2.5) | research | none | open (research). New 2026-12-09. Blocked by R15, R19 and E17 (MG-1110 goldens). About 20-75 agent hours, untested | One research commit holds the main-list sha256, the order rule, the template sha256s, the MG-1110 report and the inclusion log; MG-1110's cross-set exact-duplicate count is 0; dated before A5 if ready, and in any case before research reads any A5 output and before the paid pilot's first send | A5 (if ready); else before R06 |
| R21 | Inclusion re-check on the P07 engine; failing briefs dropped in list order, never replaced; included counts per kind recorded (design rev b 2.6) | research (runs R19 offline, 0 USD) | none | open (research). New 2026-12-09. Blocked by R19, R20 and P07 | Per-brief log on the qualified release; counts per kind recorded before the first main-block call | Before the first main-block call |
| R22 | Amendment 005 ("exploratory redesign"): records the Release, defines T1e, moves the two pilot stops from T1 (floor 100) to T1e (floor 60) (design rev b 7.4) | research (owner approval) | none | open (research). New 2026-12-09. Draft in design rev b 7.4. Blocked by O19 | Sealed with its sha256 before A5 if the owner approves; if not, the row records the owner's choice | A5 |
| R23 | KIT A15 and checklist items 1 and 9: a true attestation of AI-session authorship (NS-15-1) | research (KIT owner) | none | done (this commit). The old A15 text "I wrote this brief myself, by hand, without AI tools" was false under "Exploratory, dev briefs"; replaced with a dated note; the hand form kept for a human author only | Every brief's A15 form (AI or H) matches its real author and is recorded beside its hash in the list-freeze commit; no brief claims "without AI tools" | Before the first main-list brief (R20) |
| R24 | Study command list for the reproduction steps W, Linux and A-ind (NS-13-4), modelled on trackA-commands.md rev 2 | research | none | open (research). New 2026-12-09, research ruling. About 1 day | Frozen by sha256 before the main block; every open item closed on a dev fixture | Before the main block |
| R25 | Hand values for the E18 stats goldens (NS-10-1) | research | none (feeds E18) | open (research). New 2026-12-09. About 2 h | One golden file with a derivation line per case, committed before E18 implements | Before E18 implements (P06) |
| R26 | HL interval: name the product function and level used for the study's Wilcoxon-inverted HL interval (study400:104-106 says normal-approximation ranks at 95%); if it is hlExactInterval (exact, default 0.90), amend to level 0.95 and add an exact HL oracle method, or name the normal-approximation function covered by `hodges_lehmann_ci` (r8-oracle-protocol-review-2.md section 6) | research (design) with engineering (function) | none | open. New 2026-12-10 | The study amendment names the function and level, and the oracle covers that interval or the gap is stated | before the funding decision |

### 1.4 Owner decisions

O-slot numbers match protocol section 17 (questions 1-11 are O01-O11). O19 and O20 are questions 1 and 2 of the
exploratory design rev b, section 11.

| Id | What | Owner | Round 8 wave, group | State | Acceptance test | Needed by |
|---|---|---|---|---|---|---|
| O01 | Primary endpoints | owner | none | done (b889f1ced). "H2 and H3 (Recommended)": F2 primary H2 + H3 on E, Holm m = 2; H1 a tested secondary; "H2 alone" at 0.025 | Recorded answer with time, relayed by the PM | P06 |
| O02 | W route: one-shot whole-song plan or `aisong` | owner | none | done (this commit). "One request, as S (Recommended)": W is one request, as for S; MG-1109's W mode stands | Same | P03 |
| O03 | Who writes the withheld briefs and who is custodian | owner | none | dropped (2026-12-09, design rev b 8.2: moot after O18; research writes every brief and there is no custodian). Earlier: owner decision (reopened). Owner: "this is ridculous find a different experiment or something that doent reuire 70 hours of volunteer work". Hand-written volunteer briefs rejected | Not needed. Earlier: names a custodian outside engineering and research, or states the exception | - (earlier P05) |
| O04 | n and the reserve | owner | none | done (d565f3770): set by the adopted funding rule through O14's answer, no separate owner answer. n from T1: 100-150 if F2 is funded, else Release; the 80 USD reserve only if F2 is funded. Research reading; the PM may confirm | Protocol section 17 question 4 | P04 |
| O05 | Keep the S-nolock arm | owner | none | done (d565f3770): set by the adopted rule; S-nolock runs only if T3 and T4 are met, never dropped by cost | Protocol section 17 question 5 | P03 |
| O06 | Model and effort | owner | none | owner decision (open) | Same; pinned model id in the protocol | P06 |
| O07 | Listening volunteers, consent text, owner ratings apart. With it, NS-15-4 (2026-12-09): whether per-rater coded choices may be published; research's proposed default is aggregates only | owner | none | owner decision (open) | Same; the consent text states the publication rule (default aggregates only) and rev15 row 13's public column follows it | P06 (consent text before the first rating) |
| O08 | Private timestamped commit or a public registry | owner | none | owner decision (open) | Same | P06 |
| O09 | The independent research and statistical reviewer (P08) | owner | none | owner decision (open) | Same; reviewer named | P06 |
| O10 | May the custodian read the RC1 holdout prompts for the overlap audit | owner | none | dropped (2026-12-09, design rev b 8.2: moot; no custodian, and no holdout check is run; the paper states the gap and its reason, design rev b 2.3 item 3). Earlier: owner decision (reopened); "Custodian, with conditions (Recommended)", held pending the new brief design | Not needed. Earlier: if no, the gap is stated | - (earlier P05) |
| O11 | Scope kinds (track, section, region; chord-only stratum or not) | owner | none | done (this commit). "Equal thirds, adjustable (Recommended)": track, section, region in equal thirds, no chord-only kind; 2/5 section, 2/5 region, 1/5 track if A5 picks the continuity endpoint | Same | P03 |
| O12 | FB-008, S11-18: primary analysis on oracle values or product values. Research proposal NS-10-3 (2026-12-09): oracle values primary, product values beside them; the acceptance rule reads the sign of each estimate, whether each 95% interval excludes 0 and whether the mean-E fallback applies; a disagreement that changes any of these is reported both ways, "measurement not agreed" | owner or P08 reviewer | none | owner decision (open) | Decision row in the protocol; protocol section 10 names the three decision items | P06 |
| O13 | Study design and pilot order | owner | none | done (cabef1cf8). "i agree, as you recommneded": staged plan; F1 (master 7.3, B vs C, paid D) and F2 (REV-14, S vs W, S-nolock) on one sealed brief set; free A5 pilot first | Recorded choice with time | P03 |
| O14 | Use of the headroom | owner | none | done (c6c5f71e1). "Approve both (Recommended)": T1-T6 adopted; they decide F2, D and n. No second paid study | Recorded choice | P04 |
| O15 | XR-04 decision 6 (now XC-26): protocol as its own frozen file or a section | owner | none | done (523bef346). "Accept all recommended": Q6, its own frozen file. Protocol section 17 still lists it open (finding 2) | Recorded in the doc-cut packet, owner's words with time | P06 |
| O16 | Secondary Holm family also under "measurement not agreed" | P08 reviewer or owner | none | owner decision (open) | Decision row in the protocol | P06 |
| O17 | Separate owner activation of the 400 USD budget and keys | owner | none | owner decision (open) | Activation quoted with time, after P08, before any paid call (pilot included) | Pilot |
| O18 | Brief-source decision after the O03 rejection: Q1 how the briefs are made (recommended: a program from fixed rules and a public random number), Q2 which public random number (recommended: drand, Bitcoin block fallback), Q3 whether to check against the RC1 holdout prompts (recommended: skip and state why) | owner | none (Q1's recommended answer needs one new Round 8 feature, about 16-30 h, and amendment 005) | done (2026-12-09, owner relayed verbatim by the PM): "Exploratory, dev briefs". The withheld-brief design is dropped. Option (a), generated briefs, is not chosen. The generated-brief items (the generator id, about 16-30 h, and the generator version of amendment 005; the new 005 is R22) and the beacon items (drand with a Bitcoin fallback, `mg_evidence beacon-verify`, the BLS12-381 library and its licence review) are dropped, with no row deleted. The seed answer "drand, Bitcoin fallback (Rec.)" and the holdout answer "Skip and state why (Rec.)" are moot (design rev b, 6f54dedb2) | Answers recorded verbatim with time, relayed by the PM | - (earlier: Q1, Q2 before A5; Q3 before P07) |
| O19 | Design rev b question 1: when the owner decides the money for the paid part, and whether amendment 005 (pilot stops on T1e, floor 60) is sealed now. Recommended: decide at the funding decision, approve the pilot change now | owner | none | owner decision (open). New 2026-12-09; design rev b section 11 | Answer recorded verbatim with time, relayed by the PM | A5 (R22 waits on it) |
| O20 | Design rev b question 2: keep the small listening test (up to 40 items). Recommended: keep it; the engineering lead session holds the answer key | owner | none | owner decision (open). New 2026-12-09; design rev b section 11 | Answer recorded verbatim with time, relayed by the PM; if kept, the key holder is named | P06 |
| O21 | NS-15-3 (2026-12-09): record the Anthropic terms version per study key and review the LM Studio terms before the paid pilot | PM with the owner | none | owner decision (open). New 2026-12-09 | One dated line per key and one for LM Studio | Pilot |
| S-12 | Chord symbols | owner | none | done (owner, 2026-12-09, "No, not checked (Recommended)"; option B) | No export change; locked-chord count labelled "not independently checked" | A5 |

Settled decisions with no slot (not counted below):
- Corpora: "1. OpenEWLD (Recommended), 2. Mutopia (Recommended)" (01d9843b1). Both approved with conditions; Essen,
  Nottingham and Ryan's not approved. Protocol question 12.
- Overlap-audit tool: "Add MG-1110 (Recommended)" (88ef63c85; plan 4269488b7). Protocol question 13.
- D pilot guard: "Add the guard (Recommended)" (amendment 003, d85fcbb1f; corrected by 004, 1bda1bbfc).
- Pilot cap: "Raise the pilot cap to $28 (Recommended)" (amendment 001, 35c4038c3).
- Repeat-run guard declined: "Keep as is (Recommended)" (f82e74039).

### 1.5 Conditional, release-only and not-blocking items (for completeness)

| Id | What | Owner | Round 8 wave, group | State | Blocks | Acceptance test |
|---|---|---|---|---|---|---|
| C01 | FB-031: third key profile `as` (research check done, 06a54d5ad); strong or weaker R2 case | engineering; owner | MG-1049 | owner decision (open) | Only if the protocol needs the strong R2 case | G21d reproduces per profile; or the weaker case is stated |
| C02 | MG-1106: independent port of the baseline metrics (research input done: 3c4062bd6, amendment 001 4e2b21aff) | engineering | MG-1106 | placed | Only if a study scores baseline metrics. O14 funds no second study; CS-1 does not | 73 goldens reproduced; every planted row caught |
| C03 | FB-027: which metric-validity gaps the study covers | owner | none | owner decision (open) | No | Register states in or out per gap |
| C04 | CS-4 plan source | owner | none | not triggered: O14 funds no second study (c6c5f71e1) | Only if CS-4 runs | Recorded choice |
| C05 | Extra engineering for a second study | engineering | no row | not triggered: O14 funds no second study (c6c5f71e1) | Only if a second study runs | Defined at activation |
| C06 | MG-1104 (FB-069) | engineering | MG-1104 (in plan) | placed | No | Old name refused; planted gaming case flagged |
| C07 | MG-1105 (FB-025) | engineering | MG-1105 (in plan) | placed | No | Energy-arc metrics unknown on a re-imported file |
| C08 | MG-1107 (FB-024) | engineering | MG-1107 (in plan) | placed | No | All metric families read the same line |
| C09 | MG-1108 (FB-028) | engineering | MG-1108, after X06 | placed | No | `cli.r6_lab_arm_minor_mode` passes |
| C10 | MG-1058 (FB-022, FB-023) | engineering | MG-1058, G13 | placed | No | At least 90% of X6 pieces within 0.05, or declared velocity-dependent |
| C11 | MG-1012: byte-reproducible build; FB-014 fields. NS-13-3 (2026-12-09, proposal): if it passes on the qualified release, reproduction step W adds a second clean build of the release SHA in another folder | engineering | MG-1012, G3 | placed | No | Two clean builds give an equal release manifest; if MG-1012 has not passed, the report says "binary identity rests on the stored release folder" |
| C12 | FB-016: independent-host reproduction. NS-13-2 (2026-12-09, proposal to engineering through the PM): the second host is the macOS A-ind host unless a second Windows host exists; protocol rev 2026-12-09g section 15 (step W, Linux step, A-ind) | engineering | MG-1097, G22 | placed | No (limits the claim) | Second host reproduces integer outputs and decisions. Proposed: MG-1097's spec names the decision list of rev13-status-2026-12-09.md section 4.2 (signs, interval excludes 0, fallback applies, T1-T6, T1e, n and arms; not Holm rejections) and the trackA-commands.md section 7.2 tolerance table |
| C13 | MG-1101 (FB-018) | engineering | MG-1101, G18 | placed | No | MG-1101 tests (1)-(5) |
| C14 | FB-033, FB-034, FB-017 | engineering | MG-1094, G21 | placed | Release; No (FB-017) | W3C line; qt-docs README; no stray C math calls |
| C15 | FB-035: anonymise the owner's handle for double-blind review | owner | none | owner decision (open) | Release | Choice recorded in the release plan |
| C16 | FB-036: rewrite machine paths in the package | research | none | open (research) | Release | 0 `C:/GIT/...` lines in the package |
| C17 | Arm D planner path and continuity oracle (proposed MG-1111) | engineering | held, no id until A5 | open. Blocked by A5 | Only if D runs | Defined after A5 |
| C18 | Context control C-x (NS-10-9 (b)): C given another brief's declared context, deranged by the order seed; S9-5 row (M7 with `context_sha256` equal to another brief's declared hash), MG-1044 rule, MG-1103 generator | research (S9-5 row); engineering (MG-1044, MG-1103) | proposal only, no id | open (proposal row only; research ruling 2026-12-09). About 2 h research, 2 h engineering | No. Without it the report says a C advantage cannot be tied to the brief's own context | C-x records pass the new rule; a C-x record carrying its own brief's hash fails |

## 2. Research-owned items in order, with effort

Order follows dependencies. Effort is remaining research hours, about.

| Step | Id | Item | Waits on | Effort |
|---|---|---|---|---|
| 1 | R15 | Audit rules revision after the red team | nothing (in progress) | in progress |
| 2 | R11 | Confirm the four S-6 rulings with A1 and A2 | nothing | 0.5 h |
| 3 | R01 | G21d into the S-6 cases by specify amendment | R11 | 0.5 h |
| 4 | R02 | R7 spec reviews, six targets | E15 (amendment window) | 3 h |
| 5 | R04 | Nine-brief A5 panel and 10 pilot briefs | nothing (O11 done) | 3 h |
| 6 | R03 | Control expected values; P2 edits | R04 | 2 h |
| 7 | R22 | Seal amendment 005 | O19 | 0.5 h |
| 8 | R19 | Inclusion script (if research owns it) | owner named at MG-1045 specify | not estimated |
| 9 | R20 | Main list: write, check, freeze | R15, R19, E17 (MG-1110 goldens) | about 20-75 agent h, untested (not counted) |
| 10 | R08 | Remaining literature reads and novelty text | nothing | 2 h |
| 11 | R07 | RC1 rationale in the register (XC-24) | XC-13, XC-14 | 2 h |
| 12 | R06 | A5 analysis and F1 primary | the A5 run; R20 | 4 h |
| 13 | R09 | P06 cost and power text | R06, R07 | 1 h |
| 14 | R12 | P06 protocol assembly | R06, R08, R09, R11, R15; E06, E07; open O-slots | 4 h |
| 15 | R21 | Inclusion re-check on the P07 engine | R19, R20, P07 | not estimated |
| 16 | R13 | Gates A, B, C readiness note | E01-E17 on the release SHA; P07 | 1 h |
| 17 | R25 | Hand values for the E18 stats goldens | nothing | 2 h |
| 18 | R24 | Study command list for the reproduction steps | nothing; frozen before the main block | about 1 day (not counted) |
| | | **Total (R15, R19, R20, R21 and R24 not counted)** | | **about 25.5 h** |

R05, R10, R17, R18 and R23 are done. R14 and R16 are dropped (2026-12-09, design rev b 8.2). X06 research work runs beside
these steps in the closeout checklist.

## 3. Owner decisions still open

Through the PM, owner's words with time:
- **Before A5 (P03):** O19, when the money is decided and whether amendment 005 is sealed now (design rev b section
  11, question 1). O02, O11 and O18 are done.
- **Before P06:** O20 keep or drop the listening test (design rev b question 2); O06 model and effort; O07
  listening; O08 registration venue; O09 the P08 reviewer; O12 oracle or product values as primary (owner or P08);
  O16 secondary Holm rule (P08 or owner). With O12: research's NS-10-3 proposal. With O07: NS-15-4, whether per-rater
  coded choices may be published (default aggregates only).
- **Dropped (2026-12-09):** O03 and O10 (moot after O18; no custodian, no holdout check). O18's Q1-Q3 are moot.
- **Before the paid pilot:** O17 owner activation of the budget and keys; O21 (NS-15-3) the terms version per key and
  the LM Studio terms review (PM with the owner).
- **Conditional:** C01 strong or weaker R2 key case; C03 metric-validity scope; C15 anonymisation (release only).
- **Optional confirmation:** the PM may confirm the research reading that O04 and O05 are set by the adopted rule.

Decided tonight: O01, O02, O04, O05 (by rule), O11, O13, O14, O15, O18 ("Exploratory, dev briefs"). O19 is now the
most urgent open item.

Earlier (rev c): "The owner rejected hand-written volunteer briefs (O03), so the brief source (O18) is now the most
urgent open item."

## 4. Critical path to P06 and the paid pilot

1. **Research first (now, 0 USD).** R15 (in progress), then R11 → R01 → R02. In parallel, E15: the lead applies the
   folds to the plan entries at the amendment window.
2. **Owner scope choices.** O11, O02 and O18 done. Next: O19 before A5, then R22 (amendment 005). R04 and R03 can
   start. R20 (main list) waits on R15, R19 and MG-1110's goldens, and is frozen before A5 if ready.
3. **Wave 2 oracles and kit (Round 8 branches).** MG-1037 → MG-1102 and MG-1047 → MG-1049 → MG-1050;
   MG-1042 → MG-1043 → MG-1044 → MG-1045. MG-1103 N1 and N3 after MG-1102. MG-1110 has no dependency and can start
   once R15 fixes its goldens.
4. **Wave 3.** MG-1054 → MG-1059 → MG-1103 control P1. The longest engineering chain to A5.
5. **A5 native pilot (0 USD) → R06.** The F1 primary is chosen here. Research reads no A5 output before the list
   freeze commit (R20).
6. **P04 in parallel.** R07 and R09. No custodian and no withheld set (2026-12-09; O03, O10, R14 and R16 dropped).
   Earlier: "the custodian collects, audits (MG-1110, frozen R15 rules, R16 corpora) and seals the withheld set (O03,
   O10, R14)."
7. **P06.** R12 assembles and freezes the protocol as its own file. It needs every open O-slot before P06, MG-1047
   for the analysis version and the MG-1044 checker for the rules-file hash.
8. **After P06, before the paid pilot.** X06 sign-off (J01) → Round 8 merges into main → MG-1078, MG-1079 and
   MG-1109 → qualified release MG-1097 → MG-1098 (P07) → P08 reviewer and owner activation (O09, O17) → R21
   (inclusion re-check on P07) → R13 → paid pilot (up to 28 USD) → decision moment (T1-T6, T1e; the owner's route
   (ii) choice). R24 (study command list) is frozen before the main block; the reproduction steps W, Linux and A-ind
   run after it (protocol rev 2026-12-09g section 15).

## 5. Counts

Main table (sections 1.1-1.4 plus S-12): 67 rows (was 61). Six new rows: E18, E19, R23, R24, R25, O21.

| State | Count | Ids |
|---|---|---|
| done | 15 | R05, R10, R17, R18, R23, O01, O02, O04, O05, O11, O13, O14, O15, O18, S-12 |
| placed | 16 | E01-E14, E16, E17 |
| open | 22 | E15, E18, E19, J01, R01-R04, R06-R09, R11-R13, R15, R19-R22, R24, R25 |
| owner decision | 10 | O06-O09, O12, O16, O17, O19, O20, O21 |
| dropped | 4 | R14, R16, O03, O10 |

63 rows are live prerequisites (67 less the 4 dropped).

Section 1.5: 18 items. Placed 10 (C02, C06-C14); owner decision 3 (C01, C03, C15); open 3 (C16, C17, C18); not
triggered 2 (C04, C05).

## Change log

- rev 2026-12-09e (research; the new-study proposals adopted as research rulings on 2026-12-09: NS-10-1, NS-10-4 to
  NS-10-9 from rev10-fidelity-and-oracles.md section 6.5; NS-13-1 to NS-13-7 from rev13-status-2026-12-09.md section
  4.3; NS-15-1, NS-15-2 and NS-15-5 from rev15-artifact-manifest.md section N5; folded into the design rev c and the
  protocol rev 2026-12-09g, this commit). Engineering rows carry proposals only; the lead decides at the amendment
  window. No Round 8 file was edited. Old values below.
  1. Status and pins. Old: rev 2026-12-09d; protocol pin rev 2026-12-09f; design rev b at 6f54dedb2. New: rev
     2026-12-09e; protocol rev 2026-12-09g; design rev c; new pin rows for the NS sources and the kit.
  2. E08 state and acceptance. Old state "placed"; old acceptance "Recorded order equals the precomputed permutation;
     a planted swap fails (`seed_mismatch`)". New: NS-10-5 proposal (the design's order seed, no beacon or dice);
     acceptance "Recorded order equals the order precomputed from the frozen list hash; ...".
  3. E16 state and acceptance. Old state "placed"; old acceptance ended "the bench route byte-unchanged". New: NS-10-4
     proposal, the template-hash pre-send check (`template_mismatch`).
  4. New row E18 (NS-10-1 stats oracle methods; MG-1047 or a new id; proposal) and E19 (NS-15-5 output path
     pattern).
  5. R12 state. Old: "Draft at rev 2026-12-09d (d565f3770)". New: draft at rev 2026-12-09g with the folded items;
     section 11's Holm text still to be replaced.
  6. New rows R23 (KIT A15 and checklist items 1 and 9, NS-15-1, done this commit), R24 (study command list,
     NS-13-4) and R25 (hand values for E18).
  7. O07. Old: "Listening volunteers, consent text, owner ratings apart"; acceptance "Same"; needed by "P06". New:
     adds NS-15-4 (default aggregates only) and the consent-text rule.
  8. O12. Old: "FB-008, S11-18: primary analysis on oracle values or product values"; acceptance "Decision row in
     the protocol". New: adds research's NS-10-3 proposal; acceptance names the three decision items.
  9. New row O21 (NS-15-3 terms record, PM with the owner), owner decision (open).
  10. C11. Old: "MG-1012: byte-reproducible build; FB-014 fields"; acceptance "Two clean builds give an equal release
      manifest". New: adds the NS-13-3 step W rebuild check and its fallback sentence.
  11. C12. Old: "FB-016: independent-host reproduction"; acceptance "Second host reproduces integer outputs and
      decisions". New: NS-13-2 proposal (macOS A-ind as the second host; the 4.2 decision list; the 7.2 table).
  12. New row C18 (C-x context control, NS-10-9 (b)), a proposal row only.
  13. Section 2. Old: 16 steps, total about 23.5 h (R15, R19, R20, R21 not counted). New: 18 steps with R25 (2 h)
      and R24 (about 1 day, not counted); total about 25.5 h. R23 added to the done list.
  14. Section 3. Old "Before P06" list ended at O16; old "Before the paid pilot" was O17 only. New: NS-10-3 with O12,
      NS-15-4 with O07, O21 before the paid pilot.
  15. Section 4 step 8. New sentence on R24 and the reproduction steps. Old: ended at "the owner's route (ii)
      choice)."
  16. Counts. Old: 61 rows; done 14, placed 16, open 18, owner decision 9, dropped 4; 57 live; section 1.5 17 items,
      open 2. New: 67 rows; done 15, placed 16, open 22, owner decision 10, dropped 4; 63 live; section 1.5 18 items,
      open 3.
- rev 2026-12-09d (research; the readiness proposals of study400-exploratory-design.md rev b, 6f54dedb2, sections
  8.1-8.2, after the owner's "Exploratory, dev briefs", relayed verbatim by the PM on 2026-12-09). Rows are marked
  dropped, never deleted. Engineering rows carry research proposals only; the lead decides at the amendment window.
  Old values below.
  1. Status and pins: design rev b added (6f54dedb2). State *dropped* defined. Old: rev 2026-12-09c.
  2. O18: old "owner decision (open)", Q1-Q3 with recommended generated briefs and drand. New: done, "Exploratory, dev
     briefs"; the generated-brief and beacon items (generator id, generator version of 005, drand and Bitcoin
     fallback, `beacon-verify`, BLS12-381 library and licence review) dropped; Q1-Q3 moot. Needed by: old "Q1, Q2
     before A5; Q3 before P07".
  3. E17 (MG-1110): old acceptance "Passes the planted cases of the frozen rules file; no brief sealed until it
     passes"; old needed by "P05 (before sealing)". New: per-brief flag report to research, counts in the freeze
     commit, no brief text; HMAC keying and `rc1_holdout` class dropped; list not frozen until it passes; needed by
     the list freeze (R20), before A5 if ready (P03); fallback if late (design 8.1 item 1 (d)). State stays placed.
  4. R06: old acceptance "Dated note with estimate, interval and choice, earlier than any fresh brief is opened"; old
     blocker the A5 run only. New: the A5 note is dated after the list freeze commit; research reads no A5 output
     before it; also blocked by R20.
  5. New row R19, the inclusion script (design 8.1 item 3): research unless engineering confirms at MG-1045 specify.
  6. New rows R20 (main list and freeze), R21 (P07 inclusion re-check) and R22 (amendment 005), from design 8.2.
  7. New rows O19 and O20, design rev b section 11 questions 1 and 2, both owner decision (open).
  8. R14 (custodian hand-off): old "open (research)", blocked by R15, O18, O03, O10. New: dropped (2026-12-09).
  9. R16 (corpus copy): old "open (research)", blocked by R15 and MG-1110. New: dropped (2026-12-09), revived only if
     a THEME is used.
  10. O03 and O10: old "owner decision (reopened)". New: dropped (2026-12-09), moot after O18.
  11. R15: old acceptance "frozen when the custodian records its sha256 (B4)", needed by "P05 (before the first
      tranche audit)". New: rules sha256 in the list freeze commit; custodian roles and HMAC/`rc1_holdout` leave
      section 6; needed before MG-1110 pins its goldens.
  12. Section 2: old 14 steps, total about 24 h (R14 1 h; R16 not estimated). New: 16 steps with R19-R22, R14 and R16
      out; total about 23.5 h (R15, R19, R20, R21 not counted).
  13. Section 3: old "Before A5: O18 Q1 and Q2", "Before P05: O03 and O10", "Before P07: O18 Q3". New: O19 before A5,
      O20 before P06, O03 and O10 dropped; O18 added to the decided list.
  14. Section 4 steps 2, 5, 6 and 8: O19 and R22 before A5; no A5 output read before R20; no custodian; R21 before the
      paid pilot. Old step 6 quoted in place.
  15. Counts: old 55 rows; done 13, placed 16, open 16, owner decision 10. New: 61 rows; done 14, placed 16, open 18,
      owner decision 9, dropped 4.
- rev 2026-12-09c (research; owner answers to owner packet 1, relayed verbatim by the PM on 2026-12-09; protocol
  draft rev 2026-12-09f, this commit). Old values below.
  1. Status and pins: protocol pin now rev 2026-12-09f (this commit); owner packet 1 and the brief-source options
     added. Old: protocol rev 2026-12-09d at d565f3770.
  2. O02: old "owner decision (open)". New: done (this commit), "One request, as S (Recommended)".
  3. O11: old "owner decision (open)". New: done (this commit), "Equal thirds, adjustable (Recommended)".
  4. O03: old "owner decision (open)". New: reopened; owner's rejection quoted.
  5. O10: old "owner decision (open). The corpus decision does not answer it". New: reopened; "Custodian, with
     conditions (Recommended)" held pending the new brief design.
  6. New row O18: the brief-source decision, owner questions Q1-Q3 of study400-brief-source-options.md (69a70833e).
  7. R04: old "Blocked by O11 (scope kinds)". New: no longer blocked by O11. Section 2 step 5: old "Waits on O11".
  8. R14: old "Blocked by R15 (audit method), O03 (custodian), O10". New: adds O18. Section 2 step 7: adds O18.
  9. Section 3: old "Before A5 (P03): O02 W route; O11 scope kinds" and "Before P05: O03 ...; O10 ...", and
     "Decided tonight: O01, O04, O05 (by rule), O13, O14, O15. O03 still has the longest lead time". New: O18 Q1-Q2
     before A5, O03 and O10 reopened, O18 Q3 before P07; O02 and O11 added to the decided list.
  10. Section 4 steps 2 and 6: O02 and O11 done; O18 noted. Old step 2: "O11 and O02. R04, R03 and the A5 pilot
      depend on O11."
  11. Counts: old 54 prerequisites; done 11, owner decision 11 (O02, O03, O06-O12, O16, O17). New: 55; done 13,
      owner decision 10.
- rev 2026-12-09b (research; sources: protocol draft d565f3770, round8/integ 4269488b7 and 1334e4b3b, commits
  listed per row). Old values below.
  1. Pins: added the protocol draft, funding rule and amendments, hand-off, audit rules and red team, fold register.
     Old: findings backlog row and siblings at 7d09de9ae; r8plan at c4b46f8aa.
  2. "Finding about the plan file" became "Findings" 1-3. Old: "round8-plan.md at c4b46f8aa ends at MG-1101".
  3. E02: added FB-078 and the pin hash. Old: "G01-G22 pinned by sha256 ... (not yet in plan)".
  4. E05, E10: added FB-075. E07: added `refusal_code`, closed status set, checker codes. E13: added the budget
     profile. E09: plan commit and dependencies. Old: no hand-off items; MG-1103 "(not yet in plan)".
  5. E15: old "open" (no plan rows). New: "open (lead)", rows and folds done, plan entries wait for the amendment
     window; MG-1079 and MG-1109 added to its scope.
  6. New rows E16 (MG-1109) and E17 (MG-1110), both placed.
  7. J01: old "XR-01..XR-26", sign-off XR-26. New: XC-01..XC-31, sign-off XC-29; MG-1109 starts at X06.
  8. R01: old "open (file written; four steps left)". New: open, one step left (G21d by amendment).
  9. R05: old "open". New: done (394183433).
  10. R07: old "open (draft register exists)", XR-21. New: open, XC-24, blocked by XC-13 and XC-14.
  11. R08: old "open". New: open, prep and reads done. R09: old "open (draft in REV-14 sections 12-13)". New: open,
      sealed rule and amendments done, P06 text left.
  12. R11: old "open (provisional since 2026-12-09)". New: open, with A1 and A2. R12: draft rev d; blocked list.
  13. R14: old "open". New: open, kit done, blocked by R15, O03, O10.
  14. New rows R15 (audit rules revision in progress), R16 (corpus copy, nothing fetched), R17 (hand-off, done),
      R18 (funding rule and amendments, done).
  15. O01: old "owner decision" ("P and E as co-primaries, or E alone"). New: done (b889f1ced), H2 + H3.
  16. O04: old "owner decision" (n = 100, range 60-150, 80 USD reserve). New: done, set by the adopted rule
      (d565f3770).
  17. O05: old "owner decision" (keep or drop S-nolock). New: done, set by the adopted rule (d565f3770).
  18. O13: old "owner decision". New: done (cabef1cf8), staged plan.
  19. O14: old "owner decision" (raise n or fund a second study). New: done (c6c5f71e1), "Approve both".
  20. O15: old "owner decision". New: done (523bef346), own frozen file (finding 2).
  21. Settled decisions with no slot added: corpora, MG-1110, D pilot guard, pilot cap, repeat-run guard declined.
  22. C01, C02: wording. C04, C05: old "owner decision" and "open". New: not triggered (O14). New row C17 (arm D and
      the continuity oracle, held until A5).
  23. Section 2: old total about 31.5 h (R01 2.5 h, R05 3 h, R08 3 h, R09 2 h, R14 1.5 h). New: about 24 h, R15
      and R16 added.
  24. Section 3: old list O01-O17 open. New: O02, O03, O06-O12, O16, O17 open.
  25. Counts: old 2 done, 14 placed, 15 open, 17 owner decision (48); section 1.5 old 10 placed, 4 owner decision,
      2 open (16). New as section 5.
