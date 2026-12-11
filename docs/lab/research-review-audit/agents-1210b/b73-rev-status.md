# B73: REV and RP status table, Thu 2026-12-10

Doc-only research agent, written about 12:10-12:30 EST (plain `date`). Read-only: nothing built, run, committed or
edited apart from this new file. **Outcome-blind**: no RC1 result field was read, and no outcome is stated here.
No path containing "holdout" was opened or searched.

**File name.** b70 part 1 (L3 row) plans `agents-1210b/b73-study400-design-closure.md` for lane L3. This file took
b73 as briefed. The lead may renumber one of the two.

## 0. Pins and sources

| Key | What | Pin |
|---|---|---|
| RP | research/paper HEAD at writing | 997eb98e4 |
| RVW | `docs/lab/research-review.md` section 8 (action register REV-01..18), section 10B (progress) | RP |
| RSB | `rev-status-2026-12-09.md` rev b (111-row status, checked at 4b1009bb1) | a9fe7a9c6 |
| X06 | `x06-research-closeout-checklist.md` | 26a7b404f |
| LED | `docs/lab/paper/ledger.json` (181 features: 180 done, 1 in_progress) | 010fd163d |
| LA | `ledger-audit-2026-12-09.md` (proposed RP-188..195, not added) | 010fd163d |
| B29 | `agents-1210b/b29-13r3-research-response.md` section 3 (RP-A..H grouping of R19 tasks) | RP |
| B70 | `agents-1210b/b70/part-1-6-10.md` (lanes L1-L8), `part-5-7-8-9-11.md` | 997eb98e4 |
| LOG | `git log 4b1009bb1..997eb98e4` on research/paper (187 commits; REV-related ones cited below) | RP |

The 21 commits new since RSB were checked with `git cat-file -e` (21 of 21 exist). Older commits are taken from RSB,
RVW and LA as recorded there and were not re-checked.

## 1. State labels and lanes

States: **done** (work in the tree, commit given); **ready now** (doc-only, no RC1 outputs needed); **waiting on T6
release** (needs released RC1 outputs or the filled text after T6/the quiet window); **waiting on engineering** (lead
runs, builds or engineering-owned files); **waiting on owner** (an owner answer or an owner-held action);
**superseded** (replaced by a ruling or owner decision; nothing owed).

Lanes (b70 part 1): L1 evidence closeout; L2 publication utility; L3 tool-study design; L4 statistics and funding; L5
listening and limitations; L6 engineering requirements; L7 documentation, ledger, Spec Kit; L8 independent
criticism. The lane column gives the lane of the content. L7 also owns the closeout bookkeeping of every REV row
(b70 L7 scope "REV01-18 closeout", output b77).

## 2. REV-01..REV-18 (one row each, primary state)

| ID | Title | Owner | State | Evidence of done | Next action | Lane |
|---|---|---|---|---|---|---|
| REV-01 | Archive reconciliation (pins, hashes, read ledger) | Research | done | f9df35020, 54927f996; SOURCES.md badcabdb4; rev01-archive-reconciliation.md | Residual: empty `neto2026.pdf` in MG-doc (owner, section 3 R1) | L7 |
| REV-02 | Source-level audit of 392 counted links and contrary entries | Research | done | 352245e48, a6f090f39; rev02-source-audit.md; narrowings 6b10a1e3a, cc44d8297 | None | L7 |
| REV-03 | Freeze and migration check | Research/PM | done (superseded form G2) | Baseline-readiness note a1ceb76f6, aa7c44336; MG-769 recorded 244efc807 | PM holds C1-C3 before each window (XC-06) | L1 |
| REV-04 | X8 denominators, repair difference, accepted-only selection | Research | done | 6b2069231, 687eda93a, f68336317; MS 0ff3208ee; TR Tables T14/T15 cac7e9db4; red-team M4 05f1cd502 | None. 48/77/58 split stays a permanent lost-record limitation | L2 |
| REV-05 | Claims mapped to evidence type; no overclaim | Research | done | f01559fe7, ceb58382d | None | L2 |
| REV-06 | Question vs contribution; core narrative | Research | done | bc2552cc3, f4d39b61f, d6f21f425, c11dd3f4f, 9c7fb731c, 084b19890 | Slot fill moved to REV-11 (XC-20, XC-21; section 3 R4) | L2 |
| REV-07 | Novelty matrix with editions | Research | done | 2cb5b5766; DOI 1cb810f3d, a769c746b | None (limits disclosed: SeraEdit code, ComposerX camera-ready not archived) | L7 |
| REV-08 | Toulmin record for 80 reasons | Research | done | 325fa8624, 1ce8b13c5; contrary fixes a620862bd | None | L8 |
| REV-09 | Evidence separation, counting rule, bounds, unreviewed links | Research | done | 026197f34, ce69d9197, 627cbad30; MS 0ff3208ee; TR counting paragraph cac7e9db4; red-team fixes 945d6986f | None | L7 |
| REV-10 | Treatment fidelity, independent oracles, negative controls | Eng/Research | waiting on engineering | RC1 gaps bc2552cc3; handoff 55b47fcd7, 1ca16744c; new-study map e9ef97f94; oracle protocol reviews 64a2728f1, 13ff9bf34, 7642e90e5 (S5 closed at 6000b4aa0) | Round 8 oracles MG-1102/1103 and placements MG-1037/1044/1045/1047/1049/1050; HL interval function and level named before the study (205e4ffe1, R26) | L6 |
| REV-11 | Limitations register and per-entry fill sheets | Research | waiting on T6 release | Register 2eb716696; fill sheets a5ea7a526, d0ab9a35c, 455aed9b3, 80cbdef5a; closeout update bbaccd5ef (84 limitations); MS integration 9a18dc237; Holm forms a28530de0 | Fill 42 entries from verified results (XC-09, XC-14); apply R12-M7 in the fills; P11-P15 held proposals | L5 |
| REV-12 | Metric validity register | Research | done | 3a90162ba, dd710290c, 781f6bced; R12-M1..M6 in MS 1fa3c8e6e | R12-M7 goes with the REV-11 fills (section 3 R5) | L5 |
| REV-13 | Reproduction Tracks A/B/C | Research/Eng | waiting on engineering | Track C1 32c168faf; plan 378503f66, 3234aed39; trackA-commands b54996b80; status e9ef97f94; O5/O7/O8 4b1009bb1 | After the window: step W (XC-19), Linux A-L1..3 (XC-17), macOS M-L1..3 (XC-32), all lead builds/runs; O1-O4, O6 need lead dev-fixture runs | L6 |
| REV-14 | Matched-budget study protocols; candidate register | Research | waiting on T6 release | aa06b19fc, 85b29e809, 7feede747; fold 38e72d300; v2 design b19; prereg draft rev 2 eb3e521dd | Register cost per cell from RPT T7 (XC-24, X06 blocker). Protocol half: section 3 R7 | L3 (register part L4) |
| REV-15 | Legal artifact manifest | Research/PM | waiting on engineering | ee0addc63, c2ad026f7, c758d0b28; new-study manifest e9ef97f94; KIT A15 attestation settled 38e72d300 | W3C line in `tests/fixtures/musicxml/xsd-4.0/SOURCE.md` (engineering-owned); licence items 1-4, 7, 8 and packaging fixes before any package; nothing from RC1 is published | L2 |
| REV-16 | Paper split, figures, acceptance flow | Research | ready now | Split febaab8dd, 354e86c4b, b2b39e3dc; Figure 2 f852632a8, 0ff3208ee; TR Table T13 cac7e9db4; red-team M1-M3 05f1cd502, 945d6986f; placement plan fbc7afa15; XC-26 recorded 523bef346 | P019 cell (section 3 R9); the cut itself waits for X06 (R10) | L2 |
| REV-17 | Final citation/locator/number recheck | Research | waiting on T6 release | a620862bd, 1cb810f3d, 7e01158d3, 687eda93a, 6ebfbb92d, 738e97a45, 8b0f62aa0, e1a3f60dc; DOI a769c746b; count 113 4b1009bb1; RV note c6a7fb436, 0ec50cbd9; x12_run.py pin 25b3cdcd4 | Rerun on the filled MS and TR (XC-25), including 2.1-e | L8 |
| REV-18 | Reconcile the review with owner decisions | PM | done | c43505749, 6ebfbb92d; rev a cf7ef13e3; rev b a9fe7a9c6; this note | Rev b is now stale (section 5 S1); refresh at T6 | L7 |

**Counts (REV-01..18, primary state):** done 11 (01, 02, 03, 04, 05, 06, 07, 08, 09, 12, 18); ready now 1 (16);
waiting on T6 release 3 (11, 14, 17); waiting on engineering 3 (10, 13, 15); waiting on owner 0; superseded 0. Total 18.

X06 blockers among them (XC-29): REV-11, REV-14 (register), REV-13 (run or disposed), REV-17 (rerun). REV-06 is
signed through REV-11.

## 3. Residual sub-items (states of their own)

| # | Parent | Item | State | Evidence / source | Next action | Lane |
|---|---|---|---|---|---|---|
| R1 | REV-01 | Empty `neto2026.pdf` in MG-doc | waiting on owner | RSB section 2 | Owner replaces the file in the private repo | L7 |
| R2 | 10.5-6 / XC-28 | Owner accepts the narrower literature scope | waiting on owner | xc28-literature-scope-question.md fbc7afa15; b42 item 13 (0bde4ae8d), "at X06" | PM relays the owner's answer with time | L7 |
| R3 | 2.1-e | Regenerate the final audit's older counts | waiting on T6 release | RSB section 4 | Part of the REV-17 rerun (XC-25) | L7 |
| R4 | REV-06 | MS SLOT A-J, TR 7, 7.1, 7.2 fills | waiting on T6 release | X06 XC-20, XC-21 | Fill from verified XC-09..XC-15 | L2 |
| R5 | REV-12 | R12-M7 reporting rules for RC1 slots | waiting on T6 release | rev-integration-log-2.md:22 (not applied by instruction) | Apply when RC1 text is written | L5 |
| R6 | REV-14 | 400 USD study preregistration (b47 rev 2) | waiting on owner | eb3e521dd (all 25 b54 findings answered); b15 red team 7bb98875a; b54 9dd0556c9; b70 part 4 critical verdict 997eb98e4 | Owner choices (b42); 4 items need engineering confirmation (eb3e521dd); new dated cap and keys after Dec 13 (13.R4) | L3, L4 |
| R7 | REV-14 | Candidate register cost per cell | waiting on T6 release | XC-24 partial (254e1ea0c, cabef1cf8) | Needs RPT T7 (XC-13) | L4 |
| R8 | 17 entry-threat rows (E02..E64, E26, RP-031) | Post-run disclosures | waiting on T6 release | Fill sheets d0ab9a35c, 8aee0a64e; disclosure register | Filled with REV-11 | L1, L5 |
| R9 | REV-16 | "(one X8 cell, prompt P019)": confirm the cell from a committed file or drop it | ready now | rev16-pipeline-diagram.md section 4 item 1 still open; rev-redteam-fix-log-b.md:49 "unchanged" | Read `paper/exp/x8-results.json` near :2152; keep with a note or drop the parenthesis at MS:292 and Table 2 row 3 | L2 |
| R10 | REV-16 | The doc cut | waiting on T6 release | Owner "Accept all recommended" 523bef346 | Execute after X06 (XC-31); MG-1099 merge map b1 d89c66ed8 | L7 |
| R11 | REV-17 / red-team m11 | `v2/reproduction-rules.md:75` still says "blob" | superseded | Registered file, not editable; scope recorded in TR Table T12 (a92c80330, 05f1cd502) | None; disclosure stands | L7 |
| R12 | Red team of 12-09 REV outputs | 4 majors, 11 minors | done | fd0438a9a; fixes 945d6986f, 05f1cd502; x12_run.py pin 25b3cdcd4 | None | L8 |
| R13 | REV-04 / REV-09 / REV-16 TR side | TR sync | done | cac7e9db4 | None | L2 |
| R14 | REV-13 independent group | NS-13-1..7 | waiting on engineering | e9ef97f94; fold 38e72d300 | New study and Round 8 | L6 |
| R15 | Section 7 priorities 7-1..7-7 | Scientific priorities | waiting on owner | RSB section 8; 13.R4 arms P, P+, T | Folded into the 400 USD study (RP-D) or left open in MS section 9 | L3 |

**Counts (residuals):** done 2; ready now 1; waiting on T6 release 6; waiting on engineering 1; waiting on owner 4;
superseded 1. Total 15.

## 4. Research ledger (RP) items open or proposed

LED holds 181 features: 180 done, 1 in_progress (RP-031). RP-188..195 (LA) and RP-A..H (B29 section 3) are proposals
with no allocated id; they overlap (section 5 S5).

| ID | Title | Owner | State | Evidence of done | Next action | Lane |
|---|---|---|---|---|---|---|
| RP-031 | Provider experiments (stage 1, stage 2, report) | Research | waiting on T6 release | Ledger evidence to 010fd163d; stage 1 wire sum 7745e64e4; stage 2 and R-1..R-6 recorded per rulings 20.1 and 65 (b70 part 1, 1.1) | 0 USD offline steps, registered analysis and report fill after the window (XC-13); update ledger next_action (S3) | L1 |
| RP-188 (proposed) | REV-16 paper split, fact-checked | Research | done (work), id not allocated | LA row: febaab8dd ... e92fcb86d; red team 05f1cd502 | Lead allocates or folds into RP-C | L2 |
| RP-189 (proposed) | reviews.md / experiments.md consolidation | Research | ready now | 2ad7f4e00, e945fd0a0, 88ef63c85, d0266fbfe, 99621d858 | Close open items 21-22 or carry them; lead allocates | L7 |
| RP-190 (proposed) | 400 USD study design and protocol | Research | superseded | Inputs replaced by b19 v2 and b47 rev 2 (eb3e521dd); regrouped as RP-D | Allocate RP-D instead | L3 |
| RP-191 (proposed) | Sealed funding-trigger rule and amendments | Research/owner | waiting on owner | aa9786350, c6c5f71e1, 35c4038c3, cee7b2dd0, ebbacb814 | Owner approves or rejects amendment 003 before A5 (LA) | L4 |
| RP-192 (proposed) | RC1 disclosure register and fill sheets (REV-11) | Research | waiting on T6 release | As REV-11 | As REV-11; regrouped under RP-A | L1, L5 |
| RP-193 (proposed) | RC1 supplement R-1..R-6 block checks | Research | waiting on T6 release | Frozen 943095e2f, fe52db931; block checks 312d14308; block-status table 7c803644b; BLK record 1eb1ad657 | Supplement report reported apart, descriptive only (XC-13) | L1 |
| RP-194 (proposed) | X06 documentation cut | Research/Eng | waiting on T6 release | Decided 523bef346 | Execute at XC-31 | L7 |
| RP-195 (proposed) | Findings backlog upkeep and relay | Research | ready now | c26ed7ecb, 51932a979, a8e1f4222, 7d09de9ae, cb8aa9804, 88ef63c85 | Place the 6 entries that block the 400 USD study before its pilot | L6 |
| RP-A (proposed) | Closeout (R19-01, 02, 09, 17, 36) | Research | waiting on T6 release | B29 section 3; b13, b21, b49, b53 | b71 inventory now on process fields; final after T6 (earliest Sun 12-13 about 08:00 EST) | L1 |
| RP-B (proposed) | Lessons (R19-03, 18) | Research/Eng | ready now | b6, b9, b22, b63 9865d17f1; crosswalk b73b9a694 | b76 requirements hand-off with MG ids | L6 |
| RP-C (proposed) | Paper patches (R19-10, 25, 26, 27) | Research | ready now | b44, b51 c34ad0cd4; b7 | Outcome-free patch order (b72) | L2 |
| RP-D (proposed) | 400 USD design (R19-07, 16, 21, 28, 32) | Research | waiting on owner | As R6 | Close b47 to freeze-ready except owner choices | L3, L4 |
| RP-E (proposed) | Reviews (R19-29, 33) | Research | ready now | b15, b54 | b78 independent review of b71-b77 | L8 |
| RP-F (proposed) | Owner packet (R19-39) | Research | waiting on owner | b42 0bde4ae8d | Owner answers relayed by the PM | L7 |
| RP-G (proposed) | Listening (R19-24) | Research/owner | waiting on engineering | b5 rev 2 bd650a915; runbook rulings 66 9c030d28e; rulings 67 bf62f47d6 (new Round 8 id on MG-1045 + MG-1102) | Tool for steps 7-9 and 13; owner listening is optional | L5 |
| RP-H (proposed) | Reproduction (R19-11) | Research/Eng | waiting on engineering | As REV-13 | Legs after the window | L6 |

**Counts (RP):** done 1 (RP-188 work); ready now 5 (RP-189, RP-195, RP-B, RP-C, RP-E); waiting on T6 release 5
(RP-031, RP-192, RP-193, RP-194, RP-A); waiting on engineering 2 (RP-G, RP-H); waiting on owner 3 (RP-191, RP-D, RP-F);
superseded 1 (RP-190). Total 17. The 180 done ledger features are not listed.

## 5. Stale items (open in a record, but overtaken)

| # | Where | Stale text | Overtaken by |
|---|---|---|---|
| S1 | RSB REV-12 row | "R12-M1..M7 not yet in MS" | 1fa3c8e6e applied M1-M6; M7 deferred by instruction (rev-integration-log-2.md:22) |
| S2 | RSB REV-17 row and do-now item 2 | "RV:354-355 and RV:546 still list the DOI as open ... 113 vs 115" | c6a7fb436, 0ec50cbd9 |
| S3 | LED `next_action` | "RP-031: close stage 2 ..." | Stage 2 and R-1..R-6 recorded (rulings 20.1, 65; b70 part 1, 1.1); ledger evidence stops at 010fd163d |
| S4 | RSB REV-11, REV-14 "in progress tonight"; do-now items 3-5 | uncommitted work | Committed: bbaccd5ef, 9a18dc237, 38e72d300, cac7e9db4, fd0438a9a, 1fa3c8e6e (W2 merged) |
| S5 | LA RP-188..195 vs B29 RP-A..H | two proposed id sets for the same work | Lead should pick one. RP-190 maps to RP-D; RP-192 and RP-193 to RP-A; RP-188 to RP-C |
| S6 | LA RP-193 status | "no block run in a commit" | Block-status table 7c803644b; BLK record 1eb1ad657 |
| S7 | RSB REV-14 row | "study400-exploratory-design.md rev b" as the design | b19 v2, b47 rev 2 (eb3e521dd) and 13.R4 arms P, P+, T |
| S8 | RSB do-now item 6 | "send the XC-28 question through the PM" | In the owner packet b42 item 13 (0bde4ae8d), answer due at X06 |
| S9 | rev18-reconciliation.md | whole file | Already marked stale by RSB; not edited |
| S10 | b70 L3 output name | `b73-study400-design-closure.md` | Collides with this file's number |

## 6. Acceptance (checkable by reading this file)

- 18 REV rows, one state each; counts add to 18.
- 15 residual rows; counts add to 15.
- 17 RP rows (1 ledger in_progress, 8 LA proposals, 8 B29 proposals); counts add to 17.
- Every done row cites a commit or file; every open row names its next action and lane.
- 0 RC1 outcome values; 0 holdout paths; 0 edits to existing files.
