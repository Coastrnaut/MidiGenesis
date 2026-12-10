# REV status on 2026-12-09 (research, evening)

This note gives the current status of every row of [rev18-reconciliation.md](rev18-reconciliation.md). That file was
written at 846c44e55 and is now stale. It is not edited here.

Pins and scope:
- Checked against `research/paper` at a0c1cff24 (HEAD) and `git log 846c44e55..a0c1cff24` (217 commits).
- Line numbers are those of HEAD. The working tree has an uncommitted edit of `paper/manuscript.md` by another
  session (31 lines added: abstract, introduction "answered / open" list, main negative result). It strengthens rows
  1.2-1, 5.1-a, 5.1-b and 5.5-a. The statuses below do not depend on it.
- Nothing was built, run or committed. No ledger, registration or frozen file was touched. out/, the holdout, its
  backup and MidiGenesis-out were not opened or searched.
- Short names: MS = `paper/manuscript.md`; TR = `paper/technical-report.md`; RV = `paper/reviews.md`; X06 =
  [x06-research-closeout-checklist.md](x06-research-closeout-checklist.md) (XC ids).

## Status labels

- **done**: the work is in the tree; file:line or commit given.
- **open**: work is left that does not need RC1 outputs.
- **post-run**: the work left needs RC1 outputs (verified result files, wire logs, the operator log).
- **superseded**: replaced by an owner decision (G codes of rev18 section 1); nothing is owed.
- **new-study**: not owed for RC1; it is an input to the 400 USD study or the Round 8 work.

"X06" in the last columns: **yes** means the X06 closeout cannot be signed until it is done or disposed (XC-29).
"Now" means a doc-only agent can do it now, without RC1 outputs and without touching frozen or registered files.

## 1. What changed since rev18

- REV-06 reframe applied (bc2552cc3), then refined tonight (f4d39b61f, d6f21f425, c11dd3f4f, 9c7fb731c). MS:3 title
  and MS:8 status say internal, exploratory, not for submission.
- C08 and C17 fixed: "cannot represent" has 0 hits in MS; "2018-2021" has 0 hits in MS (1cb810f3d, 7e01158d3).
- REV-17 record fixes for SCoRe, Tan and Angermeir applied (6ebfbb92d).
- REV-04 disclosure applied: MS Table 7 (MS:642), limitation 17 (MS:1088) (6b2069231, bc2552cc3, 687eda93a).
- REV-12 carried into MS limitation 16 (MS:1082); construct checks dd710290c.
- REV-16 split done (febaab8dd, 354e86c4b, b2b39e3dc): Figure 1 (MS:211), Table 2 (MS:364).
- REV-13 reworked: order W, Linux, macOS ([rev13-reproduction-plan.md](rev13-reproduction-plan.md), 378503f66,
  3234aed39); [trackA-commands.md](trackA-commands.md) rev 2 (b54996b80); deviation items 38-40 on main (eaaf3d76d,
  8d24fd057, cb74b0013); MS reproducibility text (c11dd3f4f).
- REV-14: [rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) (aa06b19fc, synced 85b29e809),
  [rev14-candidate-studies.md](rev14-candidate-studies.md) (7feede747), `paper/candidate-studies.md` (254e1ea0c,
  cabef1cf8, 7ea7e185a, a0c1cff24). The 400 USD study is now exploratory:
  [study400-exploratory-design.md](study400-exploratory-design.md) rev b (6f54dedb2; paper text 9c7fb731c).
- REV-10 S-9/S-11 protocol clauses written (1daa3f7c2); S-6 goldens second pass (2150399d7).
- REV-11 prep: fill sheets (a5ea7a526), disclosures (d0ab9a35c, 8aee0a64e), cross-walk (455aed9b3), fill fixes
  (80cbdef5a).
- All review records merged into RV with dispositions (e945fd0a0). RV section 6 holds 22 open items.

## 2. Action register REV-01 to REV-18

| ID | Status | Evidence now | Left to do | X06 | Now |
|---|---|---|---|---|---|
| REV-01 | done | f9df35020, 54927f996; SOURCES.md badcabdb4; RV:86-96 | Empty `neto2026.pdf` in MG-doc (owner, private repo) | no | no (owner) |
| REV-02 | done | 352245e48, a6f090f39; RV:98-112 | The two unreviewed links moved to REV-09 | no | - |
| REV-03 | done | Superseded form (G2): baseline-readiness note a1ceb76f6, aa7c44336; MG-769 recorded 244efc807 | C1-C3 hold before each window (PM, XC-06) | - | - |
| REV-04 | done | 6b2069231; MS Table 7 (MS:642), limitation 17 (MS:1088); 687eda93a | None. The 6 raw-only numbers stay a permanent limitation | no | - |
| REV-05 | done | f01559fe7, ceb58382d | None | no | - |
| REV-06 | done | bc2552cc3; f4d39b61f, d6f21f425, c11dd3f4f, 9c7fb731c; MS:3, MS:8, MS sections 9-10 | Slot fill and the closeout re-check belong to REV-11 (XC-20, XC-21) | via REV-11 | - |
| REV-07 | done | 2cb5b5766; Okuda and Jo concept DOI 1cb810f3d | Limitation only: SeraEdit code and ComposerX camera-ready not archived | no | - |
| REV-08 | done | 325fa8624, 1ce8b13c5; contrary fixes a620862bd | None | no | - |
| REV-09 | open | 026197f34, ce69d9197; MS limitation 15 (MS:1078) | (a) The counting rule and the 392 vs 120-300 bounds are explained only in rev09-evidence-separation.md sections 5-6, not in MS or `paper/sources.md`. (b) The two original unreviewed links are not traced; `paper/validation-report.md:8` now says 10 (8 later uncounted additions, 974ff9f07) | no (disclose if untraced) | yes |
| REV-10 | new-study | RC1 gaps disclosed (bc2552cc3); handoff 55b47fcd7, 1ca16744c; S-9/S-11 1daa3f7c2; goldens a3e01b71a, 2150399d7 | Oracles MG-1102, MG-1103 and placements MG-1037/1044/1045/1047/1049/1050 (Round 8 engineering) | no | no (engineering) |
| REV-11 | post-run | Register 2eb716696; fill sheets a5ea7a526; d0ab9a35c, 455aed9b3, 80cbdef5a | Fill all 42 entries, run inventory, slots A-J (XC-09, XC-14, XC-20, XC-21) | **yes** | no |
| REV-12 | done | 3a90162ba, dd710290c; MS limitation 16 (MS:1082); SMF losses 1cb810f3d, 687eda93a | The 8 gaps go to CS-8 (new study) | no | - |
| REV-13 | post-run | Track C1 32c168faf; plan rev (378503f66, 3234aed39); trackA-commands rev 2 b54996b80; items 38-40 on main; MS c11dd3f4f | Steps W, Linux A-L1..3, macOS M-L1..3 (XC-19, XC-17, XC-32). trackA-commands open items O1-O8. Independent group: new study | **yes** (run or disposed) | partly (O5, O7, O8) |
| REV-14 | post-run | aa06b19fc, 85b29e809, 7feede747; `paper/candidate-studies.md`; study400-exploratory-design.md rev b | Register: RC1 cost per cell (XC-24). Protocol: new study (study400-readiness R/O rows) | **yes** (register) | no |
| REV-15 | new-study | ee0addc63, c2ad026f7, c758d0b28 | Packaging fixes before any package; the W3C line goes in `tests/fixtures/musicxml/xsd-4.0/SOURCE.md` (engineering-owned). Licence items 1-4, 7, 8 | no (nothing from RC1 is published) | no |
| REV-16 | open | Split febaab8dd, 354e86c4b, b2b39e3dc; Figure 1 MS:211; Table 2 MS:364; plan 6fc06f539 | Owner doc-cut answers (XC-26, 6 open); placement of inputs outside the split map (RV item 22); the cut itself after X06 (XC-31) | yes (XC-26 recorded or parked with default) | partly (RV item 22) |
| REV-17 | post-run | a620862bd; 1cb810f3d, 7e01158d3, 687eda93a, 6ebfbb92d, 738e97a45; delta check 8b0f62aa0; tonight's review c67742510, f4d39b61f | Rerun on the filled text (XC-25). Before that: the 113 vs 115 narrowing count and the one DOI not checked offline | **yes** | partly (count, DOI) |
| REV-18 | done | c43505749, 6ebfbb92d; refreshed by this note | None | - | - |

## 3. Section 1.2: why major revision

| # | Status | Evidence now | X06 | Now |
|---|---|---|---|---|
| 1.2-1 Answered vs deferred questions | done | bc2552cc3; MS:8, MS sections 9 and 10 | - | - |
| 1.2-2 Novelty as integration | done | REV-07 | - | - |
| 1.2-3 X8 conditioned on acceptance; flow table | done | MS Table 7 (MS:642), MS:625 | - | - |
| 1.2-4 Adjacent-domain evidence | done | REV-02, REV-08, REV-09 narrowings | - | - |
| 1.2-5 Independent evaluation | new-study | REV-10 | no | no |
| 1.2-6 Full-text audit; AI-assisted | done | REV-01, REV-02 for counted links; owner acceptance of the narrower scope is row 10.5-6 | - | - |
| 1.2-7 Migration before freeze | done | REV-03 | - | - |
| 1.2-8 Reproduction; lawful release | post-run | REV-13 steps W, A, M; release is new-study (REV-15) | yes | no |

## 4. Section 2: evidence inventory and argument structure

| # | Status | Evidence now / left | X06 | Now |
|---|---|---|---|---|
| 2.1-a Restore cache, regenerate report | done | REV-01; SOURCES.md badcabdb4 | - | - |
| 2.1-b Operative rule for indirect links | open | Explained in rev09-evidence-separation.md sections 5-6 (026197f34). Not stated in MS or `paper/sources.md` | no | yes |
| 2.1-c 392 links vs bounds 120-300 | open | Same as 2.1-b. `paper/validation-report.md:6` still prints the bounds with no note | no | yes |
| 2.1-d The two unreviewed links | open | Not traced. Unreviewed count now 10 (`paper/validation-report.md:8`; r08-register-integration.md:150) | no (disclose if untraced) | yes |
| 2.1-e Regenerate the final audit's older counts | post-run | `paper/final-audit.md` kept as written with a dated note; the regeneration is part of the REV-17 rerun (XC-25) | yes | no |
| 2.2 Track shared datasets and authors | done | REV-08 dependence flags | - | - |
| 2.3-a Break the C01/C03/C20 cycle | done | REV-08, REV-05 | - | - |
| 2.3-b Toulmin record per reason | done | REV-08 | - | - |

## 5. Section 3: the twenty claims

Counted by wording status, as in rev18. All 20 wording rows are now done. The test column is unchanged.

| Claim | Wording | Requested tests |
|---|---|---|
| C01 | done | new-study |
| C02 | done | new-study |
| C03 | done | new-study |
| C04 | done | post-run (state the grade vs construct gap with E47) + new-study |
| C05 | done (narrowed 9a074da35, c7f5935b6) | new-study |
| C06 | done | post-run (E29) + new-study |
| C07 | done | new-study |
| C08 | done (1cb810f3d; 0 "cannot represent" in MS) | new-study |
| C09 | done | new-study |
| C10 | done | post-run (E15) |
| C11 | done | new-study |
| C12 | done (ce69d9197) | none |
| C13 | done | post-run (E59; E43 not run) + new-study |
| C14 | done | none |
| C15 | done | new-study |
| C16 | done | post-run (E03 ENERGY) |
| C17 | done (1cb810f3d, 7e01158d3; 0 "2018-2021" in MS) | new-study |
| C18 | done | post-run (E31 not_estimable) |
| C19 | done | none |
| C20 | done (narrowed 9a074da35) | post-run (REV-13 steps) |

## 6. Section 5: manuscript and experiment review

| # | Status | Evidence now | X06 | Now |
|---|---|---|---|---|
| 5.1-a Shorter title; problem first | done | MS:3 title; abstract (MS:20). A further problem-first edit is uncommitted in the working tree | - | - |
| 5.1-b Answered vs open question | done | MS:8, MS sections 9 and 10 | - | - |
| 5.1-c "Repeatable on one build" | done | REV-05 | - | - |
| 5.1-d Pretrained planner; PATCH escape | done | REV-05 | - | - |
| 5.2 Novelty matrix; scoped "not found" | done | REV-07 | - | - |
| 5.3-a Pipeline diagram with units | done | Figure 1 (MS:211), Table 2 (MS:364); 354e86c4b | - | - |
| 5.3-b Chronology and provenance | done | Freeze record 3b30d4a9b, manifest cddd8b152 | - | - |
| 5.4-a X1-X8 reporting rows | done | REV-05 | - | - |
| 5.4-b X8 denominators, failure classes | done | MS Table 7 (MS:642), failure classes MS:625-630 | - | - |
| 5.5-a Negative result beside positive | done | MS:886 "Principal negative finding"; MS section 5.10 (MS:768) | - | - |
| 5.5-b No venue; no submission | superseded | G1 | - | - |

## 7. Section 6: freeze and migration

| # | Status | Evidence now | X06 | Now |
|---|---|---|---|---|
| 6.1-1 Registrations unchanged | done | Readiness note row 4; MG-769 244efc807 | - | - |
| 6.1-2 Real-shaped fixtures | done | Equivalence review; readiness note N5 | - | - |
| 6.1-3 Ties, tiny n, missingness, RNG | done | Equivalence review; MG-976..982 | - | - |
| 6.1-4 Renames keep estimands | done | Equivalence review | - | - |
| 6.1-5 Tracks reported apart | post-run | Track C done (32c168faf). Steps W, Linux A, macOS A-ind wait for the window (REV-13) | yes | no |
| 6.1-6 Record pins source and builds | done | Readiness note Addendum 2; 7ca98310d | - | - |

Entry threats (rev18 section 8.2). All are disclosures. The pre-run sentences are in the fill sheets and the
disclosure register (d0ab9a35c, 8aee0a64e). Outcomes need the runs.

| Entry | Status | X06 |
|---|---|---|
| E02 floor, partial ablation | post-run | yes (via REV-11) |
| E03 ENERGY | post-run | yes |
| E04/E32 planted labels; E32 part 2 not run | post-run | yes |
| E05/E06/E08 fault-model scope | post-run | yes |
| E10 equal budget, same proxy (guard fields d0ab9a35c) | post-run | yes |
| E15 poll coverage; FZ-08 | post-run | yes |
| E17 24-song scope | post-run | yes |
| E29 tied pairs, effective n (quiet window, XC-38) | post-run | yes |
| E31 not_estimable, B = C | post-run | yes |
| E39 coverage, default mixed | post-run | yes |
| E43 power, stratum M | superseded (not_run / holdout_sealed, G3) | listed in XC-09 only |
| E44 24 clusters | post-run | yes |
| E47/E50 checker, not live LLM | post-run | yes |
| E51/E52 reference status | post-run | yes |
| E59 composite parity (guard fields) | post-run | yes |
| E63 parser-only margin | superseded (not_run / holdout_sealed, G3) | listed in XC-09 only |
| E64 format-loss list | post-run | yes |
| E26 and artifact pack | post-run | yes |
| Holm family, p = 1, achieved power | superseded (RC1 p-values exploratory; XC-12 still computes them) | no |
| RP-031 exploratory, cap 40 USD | post-run (report skeleton 22c03a4ec, rulings 15883d90a, pins c0727899d) | yes (XC-13) |

## 8. Section 7: scientific priorities

All seven are **new-study**. The 400 USD study is now exploratory on research-written dev briefs
(study400-exploratory-design.md rev b). It asks about scoped regeneration under locks and declared context (MS section
10.3). It does not take up the primary question.

| # | Status | Note |
|---|---|---|
| 7-1 Hybrid causal contrast | new-study | Not in the 400 USD design; stays open (MS section 9) |
| 7-2 Plan vs engine | new-study | Candidate register |
| 7-3 Matched role comparison | new-study | RC1 arm C vs D is the only registered contrast, exploratory |
| 7-4 Grounding and repair vs resampling | new-study | Closest to CS-1 (scoped vs whole-song regeneration) |
| 7-5 Metric validity, independent oracles | new-study | Round 8 MG-1102, MG-1103; CS-8 |
| 7-6 Artifact, interoperability, reproduction | new-study | Round 8 roundtrip work; REV-13 independent group |
| 7-7 Album work | new-study | Secondary |

## 9. Sections 10 and 10A: the full-text audit

| # | Status | Evidence now / left | X06 | Now |
|---|---|---|---|---|
| 10.5-1 Archive reconciled | done | REV-01 | - | - |
| 10.5-2 All 547 paper files read | superseded | G1, G5 | - | - |
| 10.5-3 Every counted and contrary link has a verdict | done | REV-02, REV-08 | - | - |
| 10.5-4 All 807 PDFs read in full | new-study | Targeted reading for the study | no | no |
| 10.5-5 Warrant and counterargument | done | REV-08 | - | - |
| 10.5-6 Owner accepts the narrower scope | open | RV item 8; XC-28 partial | **yes** | partly (draft the owner question) |
| 10A.4-1 Directness per proposition | done | REV-02; d4fd298fd, 7e01158d3 | - | - |
| 10A.4-2 Four validity predicates; empty-plan control | new-study | REV-10 S-items | no | no |
| 10A.4-3 X1 unit and interval | done | MS:438-439, MS:493; TR:642-644 | - | - |
| 10A.4-4 X2 directional vs two-sided; metre prose-only | open | TR:649 says two-sided; no note reconciles the directional question or the metre arm description | no | yes |
| 10A.4-5 Historical compiler identity | done | MS:415; TR:704 (deviation 18), TR:745-748 (MSVC 19.51.36260.0 from the build tree) | - | - |
| 10A.4-6 Separate hash columns | open | Done for links (rev01-link-ledger.csv). MS and TR still name hashes without saying which object each covers | no | yes |
| 10A.5 Next actions (pointer, not counted) | - | Rows of section 2 | - | - |
| 10A.5 Cleanup only through clean.md | superseded | G5 (Round 8 doc phase; XC-26, XC-31) | - | - |

## 10. Counts

111 rows, counted as in rev18 (claim rows by wording; the 10A.5 pointer row not counted).

| Status | rev18 (846c44e55) | Now (a0c1cff24) |
|---|---|---|
| done | 43 + 5 superseded form = 48 | 61 |
| open | 32 | 8 |
| post-run | 18 | 24 |
| superseded | 13 | 6 |
| new-study | (in "superseded") | 12 |
| Total | 111 | 111 |

By section, now: REV register 10 done, 2 open, 4 post-run, 2 new-study. Section 1.2: 6 done, 1 post-run, 1
new-study. Section 2: 4 done, 3 open, 1 post-run. Claims: 20 done. Section 5: 10 done, 1 superseded. Section 6.1:
5 done, 1 post-run. Entry threats: 17 post-run, 3 superseded. Priorities: 7 new-study. Sections 10/10A: 6 done, 3
open, 2 superseded, 2 new-study.

The 8 open rows: REV-09, REV-16, 2.1-b, 2.1-c, 2.1-d, 10.5-6, 10A.4-4, 10A.4-6.

Blockers. No run blocker. For X06 the remaining research blockers are REV-11, REV-14 (register cost per cell),
REV-13 (steps run or disposed), REV-17 (rerun), 2.1-e, the entry rows, and 10.5-6 (owner). REV-06 is no longer a
blocker. REV-16 needs only XC-26 recorded or parked with its default.

## 11. Doable now (doc-only, no RC1 outputs, no frozen or registered file)

None of these touches frozen.json, multiplicity_registry.json, experiments-r6.md, claim-table-rules.md,
v2/decision-rules.md, freeze.py, paid-supplement-draft.md, rp031-protocol.md, deviations.md, v2/deviation-log.md,
study400-funding-triggers.md or amendments 001-004. MS edits must wait for, or merge with, the uncommitted manuscript
pass now in the working tree.

1. **REV-09 / 2.1-b, 2.1-c: counting rule and bounds into the paper.** Add two or three sentences to MS limitation 15
   (MS:1078) and to the method part of `paper/sources.md` (above the generated marker): indirect links count under
   the `tools/integrate.py` rule; 392 exceeds the 120-300 planning bounds because review and red-team rounds added
   links, and the tool checks only the lower bound. Source: rev09-evidence-separation.md sections 5-6.
2. **REV-09 / 2.1-d: trace the unreviewed links.** Read `paper/evidence/literature/C??.json` and `review-*.json`
   (read-only). Identify the 2 original unreviewed links and list all 10 now reported, with claim, reason and
   counted yes/no. Write a short disposition note in this folder; propose one disclosure sentence if any stays
   untraced.
3. **10A.4-4: X2 registration note.** Read `paper/preregistration.json` (read-only). Write a short note in TR section
   6.2 (and one sentence in MS section 5.2): the question is directional, the family test is two-sided, and the arm
   text says metre is prose-only while the tables score both. State which form the analysis used. Do not add a
   deviation item.
4. **10A.4-6: hash scope.** Add a small table to TR section 11: Git blob SHA, source-register PDF sha256, archive
   index sha256, bin-root manifest sha256, each with what it covers. Point the MS reproducibility statement at it.
5. **REV-17 pre-steps.** Reconcile the 113 vs 115 narrowing count in the wording_log (REV-02). Check the one DOI not
   checkable offline through Crossref or DataCite (OpenAlex key rule applies). Record both in RV REV-17.
6. **REV-16: placement table for inputs outside the split map (RV item 22).** For `novelty-matrix.md`, `baseline.md`,
   `exp/x8-results.md`, `v2/*` and the rest, propose a target among the 11 files or "history in Git". Plan only; no
   move or delete before the XC-26 decisions.
7. **REV-13: Track A writing items.** In trackA-commands.md section 10, close O5 (run-notes line for `--timeout
   600`), O7 (`{LIST}` from experiments.md section 5 and the RP-031 / R-1..R-6 path tables, no search under out/)
   and O8 (stage 2 n formula). O1-O4 and O6 need dev-fixture runs by the lead and stay open.
8. **10.5-6: owner question.** Draft one paste-ready question for the XC-28 packet: accept the narrowed literature
   scope (392 counted links read in REV-02 and 527 contrary entries checked in REV-08; `paper/sources.md` now
   lists 539 contrary entries; not all 807 PDFs), with the stated limitation. Sent through the
   PM; the answer itself is the owner's.

## 12. Waiting on RC1 outputs

| Item | Needs | X06 item |
|---|---|---|
| REV-11 and the 17 post-run entry rows | Verified result files, run inventory | XC-09, XC-14, XC-20, XC-21 |
| REV-06 slot fill (SLOT A-J, TR 7, 7.1, 7.2) | XC-09 to XC-15 | XC-20, XC-21, XC-15 |
| REV-14 register cost per cell | RP-031 report T7 | XC-13, XC-24 |
| REV-13, 1.2-8, 6.1-5, C20 tests | Stored outputs; window over | XC-19, XC-17, XC-32 |
| REV-17 rerun and 2.1-e | Filled MS and TR | XC-25 |
| RP-031 row | Stage 2 and supplement lines | XC-13 |
| C04, C06, C10, C13, C16, C18 test parts | E47, E29, E15, E59, E03, E31 outcomes | XC-14 |

Not waiting on RC1 and not doable by a doc-only agent: REV-01 `neto2026.pdf` (owner); REV-10 oracles and REV-13
independent group (Round 8 engineering, new study); REV-15 packaging line (engineering-owned fixture file); REV-16
doc-cut answers (owner, XC-26); trackA-commands O1-O4, O6 (lead runs on dev fixtures).
