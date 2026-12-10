# REV status on 2026-12-09 (research, evening), rev b

This note gives the current status of every row of [rev18-reconciliation.md](rev18-reconciliation.md). That file was
written at 846c44e55 and is now stale. It is not edited here.

Rev b re-checks every row that tonight's commits touched. The old values are kept in section 13 (change log).

Pins and scope:
- Rev a (cf7ef13e3) was checked at a0c1cff24. Rev b is checked against `research/paper` at 4b1009bb1 (HEAD), with
  `git log --oneline cf7ef13e3..HEAD` (11 commits: f68336317, f852632a8, e9ef97f94, 627cbad30, a92c80330, e1a3f60dc,
  a769c746b, 0ff3208ee, fbc7afa15, 781f6bced, 4b1009bb1). The REV-06 leftovers commit 084b19890 and the doc-cut
  decision 523bef346 landed before cf7ef13e3; rev a called the first an uncommitted edit and missed the second.
- Line numbers are those of HEAD.
- Running tonight, not committed at HEAD (working-tree edits or untracked files): REV-11 limitations
  (`rev11-limitations-register.md`, `rev11-fill-sheets.md`), the new-study fold (`study400-exploratory-design.md`,
  `study400-readiness.md`, `rev14-new-study-protocol-draft.md`, `r14-brief-authoring.md`), the red team (no file yet)
  and the TR sync (`paper/technical-report.md`, `tr-rev-sync-log.md` untracked). Their rows are marked "in progress
  tonight". Their base status does not change until they commit. REV-12, Track A O5/O7/O8, the narrowing count (113) and
  the XC-28 question committed during this pass (781f6bced, 4b1009bb1, fbc7afa15) and are re-checked here.
- Nothing was built, run or committed. No ledger, registration or frozen file was touched. out/, the holdout, its
  backup, MidiGenesis-out and .autonomy/evidence were not opened or searched.
- Short names: MS = `paper/manuscript.md`; TR = `paper/technical-report.md`; RV = `paper/reviews.md`; X06 =
  [x06-research-closeout-checklist.md](x06-research-closeout-checklist.md) (XC ids).

## Status labels

- **done**: the work is in the tree; file:line or commit given.
- **open**: work is left that does not need RC1 outputs.
- **post-run**: the work left needs RC1 outputs (verified result files, wire logs, the operator log).
- **superseded**: replaced by an owner decision (G codes of rev18 section 1); nothing is owed.
- **new-study**: not owed for RC1; it is an input to the 400 USD study or the Round 8 work.
- **in progress tonight**: an added mark, not a status. An agent is working on the row and its file is not committed.
  The base status stays in the Status column.

"X06" in the last columns: **yes** means the X06 closeout cannot be signed until it is done or disposed (XC-29).
"Now" means a doc-only agent can do it now, without RC1 outputs and without touching frozen or registered files.

## 1. What changed since rev a

- REV-04 final: X8 flow table with denominators by arm, failure classes by elimination, the repair-turn difference
  and the lost-record limitation (f68336317). Applied to MS (0ff3208ee): Table 7 by arm (MS:704), failure classes in
  section 5.8, C01 counts add to 46, limitation 17 (MS:1165), abstract marks 58 as a lost-record count.
- REV-09 closed: counting rule, the 392 vs 120-300 bounds and the two unreviewed links traced in
  rev09-evidence-separation.md sections 8-10 (627cbad30). RoCo (C04-R3) and AGDebugger (C05-R4) are uncounted; the
  register now holds 10 unreviewed links, none counted. Applied to MS limitation 15 (MS:1149-1157) and the
  introduction (0ff3208ee).
- REV-16 units diagram: rev16-pipeline-diagram.md (f852632a8). MS Figure 2 (MS:458, 0ff3208ee). "diagnostic P019"
  relabelled "(one X8 cell, prompt P019)" at MS:292 and Table 2 row 3 (MS:386).
- REV-10/13/15 new-study halves (e9ef97f94): rev10-fidelity-and-oracles.md section 6 (9 gaps, NS-10-1..9);
  rev13-status-2026-12-09.md (RC1 status and NS-13-1..7; replaces the stale rev18 REV-13 text);
  rev15-artifact-manifest.md new-study manifest (NS-15-1..5; flags the KIT A15 attestation conflict).
- TR X2 registration note (TR:837-838) and hash-scope Table T12 (TR:1836) (a92c80330). MS X2 sentence (MS:583) and
  the T12 pointer in the reproducibility statement (MS:1319) (0ff3208ee).
- REV-17 recheck of tonight's MS text: 53 ok, 5 wrong, 0 unsourced (e1a3f60dc). The 5 fixes W1-W5 and the optional
  item 41 summary are in MS (0ff3208ee; heading "Summary of items 26-41", MS:514). The same commit labels the manifest
  hash in rev13-reproduction-plan.md as a file sha256 of LF bytes (blob 874881e3).
- REV-17 DOI: Okuda and Jo concept DOI 10.5281/zenodo.8329764 confirmed in DataCite; the version read is 8329765; no
  fix (a769c746b, rev17-doi-check.md).
- Integration record: rev-integration-log-1.md (0ff3208ee). Every proposal's old text was found once; none skipped.
- XC-28 owner question on the narrowed literature scope (xc28-literature-scope-question.md) and the placement plan for
  inputs outside the REV-16 split map, RV item 22 (rev16-placement-extra.md) (fbc7afa15).
- REV-12 per-metric register: 150 of 150 named metrics on six fields, 42 RC1 primaries mapped, all guards or
  descriptions, none a quality claim; manuscript proposals R12-M1..M7, not yet applied (781f6bced).
- Track A: O5, O7, O8 closed in writing in trackA-commands.md section 10.1; REV-17 narrowing count settled at 113
  (rev17-narrowing-count.md: 114 adds the REV-05 C01-R1 entry, 115 adds a REV-17 entry quoting the label) (4b1009bb1).
- XC-26: the doc-cut packet records the owner's "Accept all recommended" for all six questions on 2026-12-09
  (523bef346, before rev a). Rev a still listed them as open; that was wrong.

## 2. Action register REV-01 to REV-18

| ID | Status | Evidence now | Left to do | X06 | Now |
|---|---|---|---|---|---|
| REV-01 | done | f9df35020, 54927f996; SOURCES.md badcabdb4; RV:86-96 | Empty `neto2026.pdf` in MG-doc (owner, private repo) | no | no (owner) |
| REV-02 | done | 352245e48, a6f090f39; RV:98-112 | None. The two unreviewed links are traced under REV-09 (627cbad30) | no | - |
| REV-03 | done | Superseded form (G2): baseline-readiness note a1ceb76f6, aa7c44336; MG-769 recorded 244efc807 | C1-C3 hold before each window (PM, XC-06) | - | - |
| REV-04 | done | 6b2069231, 687eda93a; final flow table and failure classes f68336317; MS Table 7 by arm (MS:704), section 5.8, limitation 17 (MS:1165) 0ff3208ee | None. The 48 / 77 / 58 split and the reason words stay unverifiable (permanent limitation). TR side: TR sync, in progress tonight | no | - |
| REV-05 | done | f01559fe7, ceb58382d | None | no | - |
| REV-06 | done | bc2552cc3; f4d39b61f, d6f21f425, c11dd3f4f, 9c7fb731c; leftovers 084b19890 (rev06-leftovers-log.md); MS:3, MS:8, MS sections 9-10 | Slot fill and the closeout re-check belong to REV-11 (XC-20, XC-21) | via REV-11 | - |
| REV-07 | done | 2cb5b5766; Okuda and Jo concept DOI 1cb810f3d, confirmed a769c746b | Limitation only: SeraEdit code and ComposerX camera-ready not archived | no | - |
| REV-08 | done | 325fa8624, 1ce8b13c5; contrary fixes a620862bd | None | no | - |
| REV-09 | done | 026197f34, ce69d9197; rule, bounds and unreviewed links 627cbad30 (rev09-evidence-separation.md sections 8-10); MS limitation 15 (MS:1149-1157) and introduction 0ff3208ee | None. `paper/sources.md` is generated and already names the `tools/integrate.py` counting rule (sources.md:3); `validation-report.md` is generated and not edited | no | - |
| REV-10 | new-study | RC1 gaps disclosed (bc2552cc3); handoff 55b47fcd7, 1ca16744c; S-9/S-11 1daa3f7c2; goldens a3e01b71a, 2150399d7; new-study map e9ef97f94 (rev10 section 6) | Oracles MG-1102, MG-1103 and placements MG-1037/1044/1045/1047/1049/1050 (Round 8 engineering). NS-10-1..9 accepted by their owners; READY R01, R02, R03, R11; O12; C01 | no | no (engineering, owners) |
| REV-11 | post-run; **in progress tonight** | Register 2eb716696; fill sheets a5ea7a526; d0ab9a35c, 455aed9b3, 80cbdef5a; uncommitted register edit tonight | Fill all 42 entries, run inventory, slots A-J (XC-09, XC-14, XC-20, XC-21) | **yes** | no |
| REV-12 | done | 3a90162ba, dd710290c; MS limitation 16 (MS:1159); SMF losses 1cb810f3d, 687eda93a; per-metric register 781f6bced (rev12-metric-validity.md) | Proposals R12-M1..M7 not yet in MS (optional wording). The 8 gaps go to CS-8 (new study) | no | yes (R12-M1..M7) |
| REV-13 | post-run | Track C1 32c168faf; plan rev (378503f66, 3234aed39); trackA-commands rev 2 b54996b80; items 38-40 on main; MS c11dd3f4f; status note e9ef97f94; manifest-hash label e1a3f60dc; O5, O7, O8 closed in writing 4b1009bb1 (trackA-commands.md section 10.1) | Steps W, Linux A-L1..3, macOS M-L1..3 (XC-19, XC-17, XC-32). O1-O4, O6 need lead dev-fixture runs. Independent group: new study (NS-13-1..7) | **yes** (run or disposed) | no (lead runs) |
| REV-14 | post-run; **in progress tonight** | aa06b19fc, 85b29e809, 7feede747; `paper/candidate-studies.md`; study400-exploratory-design.md rev b; new-study fold uncommitted tonight | Register: RC1 cost per cell (XC-24). Protocol: new study (study400-readiness R/O rows; NS-10, NS-13, NS-15 proposals to place) | **yes** (register) | no |
| REV-15 | new-study | ee0addc63, c2ad026f7, c758d0b28; new-study manifest e9ef97f94 | Packaging fixes before any package; the W3C line goes in `tests/fixtures/musicxml/xsd-4.0/SOURCE.md` (engineering-owned). Licence items 1-4, 7, 8. NS-15-1..5 (KIT A15 attestation for research-written briefs first) | no (nothing from RC1 is published) | no |
| REV-16 | open | Split febaab8dd, 354e86c4b, b2b39e3dc; Figure 1 MS:227; Table 2 MS:380; plan 6fc06f539; XC-26 answered, owner "Accept all recommended" for all six (523bef346, doc-cut-decision-packet.md); units diagram f852632a8; Figure 2 MS:458 and P019 relabel 0ff3208ee; placement plan for RV item 22 fbc7afa15 (rev16-placement-extra.md) | The P019 cell's code (confirm from a committed file or drop the parenthesis). The cut itself after X06 (XC-31); nothing moves before then | no (XC-26 recorded) | yes (P019) |
| REV-17 | post-run | a620862bd; 1cb810f3d, 7e01158d3, 687eda93a, 6ebfbb92d, 738e97a45; delta check 8b0f62aa0; c67742510, f4d39b61f; tonight's recheck e1a3f60dc, fixes W1-W5 in MS 0ff3208ee; DOI a769c746b; narrowing count 113 4b1009bb1 (rev17-narrowing-count.md) | Rerun on the filled text (XC-25). Both pre-steps are done. RV:354-355 and RV:546 still list the DOI as open, and RV:546 still names "the 113 vs 115 count"; record a769c746b and 113 there | **yes** | partly (RV note) |
| REV-18 | done | c43505749, 6ebfbb92d; refreshed by this note (rev a cf7ef13e3, rev b) | None | - | - |

## 3. Section 1.2: why major revision

| # | Status | Evidence now | X06 | Now |
|---|---|---|---|---|
| 1.2-1 Answered vs deferred questions | done | bc2552cc3, 084b19890; MS:8, MS sections 9 and 10 | - | - |
| 1.2-2 Novelty as integration | done | REV-07 | - | - |
| 1.2-3 X8 conditioned on acceptance; flow table | done | f68336317, 0ff3208ee; MS Table 7 by arm (MS:704), section 5.8 | - | - |
| 1.2-4 Adjacent-domain evidence | done | REV-02, REV-08, REV-09 narrowings; MS limitation 15 (0ff3208ee) | - | - |
| 1.2-5 Independent evaluation | new-study | REV-10 (section 6, e9ef97f94) | no | no |
| 1.2-6 Full-text audit; AI-assisted | done | REV-01, REV-02 for counted links; owner acceptance of the narrower scope is row 10.5-6 | - | - |
| 1.2-7 Migration before freeze | done | REV-03 | - | - |
| 1.2-8 Reproduction; lawful release | post-run | REV-13 steps W, A, M; release is new-study (REV-15, e9ef97f94) | yes | no |

## 4. Section 2: evidence inventory and argument structure

| # | Status | Evidence now / left | X06 | Now |
|---|---|---|---|---|
| 2.1-a Restore cache, regenerate report | done | REV-01; SOURCES.md badcabdb4 | - | - |
| 2.1-b Operative rule for indirect links | done | rev09-evidence-separation.md section 8 (627cbad30); MS limitation 15 (MS:1149-1152, 0ff3208ee). Directness never decided the count | - | - |
| 2.1-c 392 links vs bounds 120-300 | done | rev09 section 9 (627cbad30): only the two-work minimum was enforced; capped at 3 per reason the total is 239. MS:1155-1157 (0ff3208ee). `validation-report.md:6` is generated and keeps the bounds; MS explains them | - | - |
| 2.1-d The two unreviewed links | done | rev09 section 10 (627cbad30): RoCo (C04-R3) and AGDebugger (C05-R4), both uncounted; 10 unreviewed now, none counted (matrix rows listed). MS:1157 (0ff3208ee) | - | - |
| 2.1-e Regenerate the final audit's older counts | post-run | `paper/final-audit.md` kept as written with a dated note; the regeneration is part of the REV-17 rerun (XC-25) | yes | no |
| 2.2 Track shared datasets and authors | done | REV-08 dependence flags | - | - |
| 2.3-a Break the C01/C03/C20 cycle | done | REV-08, REV-05 | - | - |
| 2.3-b Toulmin record per reason | done | REV-08 | - | - |

## 5. Section 3: the twenty claims

Counted by wording status, as in rev18. All 20 wording rows are done. None was touched tonight. The test column is
unchanged.

| Claim | Wording | Requested tests |
|---|---|---|
| C01 | done (counts add to 46, 0ff3208ee) | new-study |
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
| C17 | done (1cb810f3d, 7e01158d3; 0 "2018-2021" in MS, rechecked e1a3f60dc) | new-study |
| C18 | done | post-run (E31 not_estimable) |
| C19 | done | none |
| C20 | done (narrowed 9a074da35) | post-run (REV-13 steps) |

C01's wording edit tonight (M3) is a count fix inside a done row; it does not change the count.

## 6. Section 5: manuscript and experiment review

| # | Status | Evidence now | X06 | Now |
|---|---|---|---|---|
| 5.1-a Shorter title; problem first | done | MS:3 title; abstract leads with the problem (084b19890); W1 "development briefs" (0ff3208ee) | - | - |
| 5.1-b Answered vs open question | done | 084b19890; MS:8, MS sections 9 and 10 | - | - |
| 5.1-c "Repeatable on one build" | done | REV-05 | - | - |
| 5.1-d Pretrained planner; PATCH escape | done | REV-05 | - | - |
| 5.2 Novelty matrix; scoped "not found" | done | REV-07 | - | - |
| 5.3-a Pipeline diagram with units | done | Figure 1 (MS:227), Table 2 (MS:380); 354e86c4b; units per boundary Figure 2 (MS:458; f852632a8, 0ff3208ee) | - | - |
| 5.3-b Chronology and provenance | done | Freeze record 3b30d4a9b, manifest cddd8b152 | - | - |
| 5.4-a X1-X8 reporting rows | done | REV-05 | - | - |
| 5.4-b X8 denominators, failure classes | done | f68336317, 0ff3208ee; MS Table 7 by arm (MS:704), failure classes in section 5.8 | - | - |
| 5.5-a Negative result beside positive | done | 084b19890; MS:956 "Principal negative finding"; MS section 5.10 (MS:838) | - | - |
| 5.5-b No venue; no submission | superseded | G1 | - | - |

## 7. Section 6: freeze and migration

| # | Status | Evidence now | X06 | Now |
|---|---|---|---|---|
| 6.1-1 Registrations unchanged | done | Readiness note row 4; MG-769 244efc807 | - | - |
| 6.1-2 Real-shaped fixtures | done | Equivalence review; readiness note N5 | - | - |
| 6.1-3 Ties, tiny n, missingness, RNG | done | Equivalence review; MG-976..982 | - | - |
| 6.1-4 Renames keep estimands | done | Equivalence review | - | - |
| 6.1-5 Tracks reported apart | post-run | Track C done (32c168faf). Steps W, Linux A, macOS A-ind wait for the window (REV-13; status e9ef97f94) | yes | no |
| 6.1-6 Record pins source and builds | done | Readiness note Addendum 2; 7ca98310d | - | - |

Entry threats (rev18 section 8.2). All are disclosures. The pre-run sentences are in the fill sheets and the
disclosure register (d0ab9a35c, 8aee0a64e). Outcomes need the runs. None was touched tonight. rev10 section 2
(e9ef97f94) maps what each family can and cannot supply; it changes no status.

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

All seven are **new-study**. The 400 USD study is exploratory on research-written dev briefs
(study400-exploratory-design.md rev b; a fold of tonight's NS proposals is in progress, uncommitted). It asks about
scoped regeneration under locks and declared context (MS section 10.3). It does not take up the primary question.

| # | Status | Note |
|---|---|---|
| 7-1 Hybrid causal contrast | new-study | Not in the 400 USD design; stays open (MS section 9) |
| 7-2 Plan vs engine | new-study | Candidate register |
| 7-3 Matched role comparison | new-study | RC1 arm C vs D is the only registered contrast, exploratory |
| 7-4 Grounding and repair vs resampling | new-study | Closest to CS-1 (scoped vs whole-song regeneration) |
| 7-5 Metric validity, independent oracles | new-study | Round 8 MG-1102, MG-1103; CS-8; rev10 section 6 gaps NS-10-1..9 (e9ef97f94) |
| 7-6 Artifact, interoperability, reproduction | new-study | Round 8 roundtrip work; REV-13 independent group (NS-13-1..7); REV-15 manifest (NS-15-1..5) (e9ef97f94) |
| 7-7 Album work | new-study | Secondary |

## 9. Sections 10 and 10A: the full-text audit

| # | Status | Evidence now / left | X06 | Now |
|---|---|---|---|---|
| 10.5-1 Archive reconciled | done | REV-01 | - | - |
| 10.5-2 All 547 paper files read | superseded | G1, G5 | - | - |
| 10.5-3 Every counted and contrary link has a verdict | done | REV-02, REV-08 | - | - |
| 10.5-4 All 807 PDFs read in full | new-study | Targeted reading for the study | no | no |
| 10.5-5 Warrant and counterargument | done | REV-08 | - | - |
| 10.5-6 Owner accepts the narrower scope | done (research part) | RV item 8; owner question drafted and committed (xc28-literature-scope-question.md, fbc7afa15). Left: the owner's answer, sent through the PM (XC-28). No research work is left | **yes** (owner answer) | no (owner) |
| 10A.4-1 Directness per proposition | done | REV-02; d4fd298fd, 7e01158d3 | - | - |
| 10A.4-2 Four validity predicates; empty-plan control | new-study | REV-10 S-items; rev10 section 6.3 controls (e9ef97f94) | no | no |
| 10A.4-3 X1 unit and interval | done | MS:438-439, MS:493; TR:642-644 (lines as of rev a; not re-read) | - | - |
| 10A.4-4 X2 directional vs two-sided; metre prose-only | done | TR:837-838 registration note: directional question, two-sided tests, the analysis used the two-sided form; metre readings; no deviation (a92c80330). MS:583 (0ff3208ee) | - | - |
| 10A.4-5 Historical compiler identity | done | MS:415; TR:704 (deviation 18), TR:745-748 (lines as of rev a; not re-read) | - | - |
| 10A.4-6 Separate hash columns | done | TR Table T12 (TR:1836, a92c80330); MS reproducibility pointer (MS:1319, 0ff3208ee); rev13 manifest hash labelled a file sha256 of LF bytes, blob 874881e3 (e1a3f60dc). `v2/reproduction-rules.md:75` is registered and keeps "blob"; T12 records the scope | - | - |
| 10A.5 Next actions (pointer, not counted) | - | Rows of section 2 | - | - |
| 10A.5 Cleanup only through clean.md | superseded | G5 (Round 8 doc phase; XC-26, XC-31) | - | - |

## 10. Counts

111 rows, counted as in rev18 (claim rows by wording; the 10A.5 pointer row not counted). "In progress tonight" is
not a status; those rows are counted under their base status.

| Status | rev18 (846c44e55) | Rev a (a0c1cff24) | Rev b (4b1009bb1) |
|---|---|---|---|
| done | 43 + 5 superseded form = 48 | 61 | 68 |
| open | 32 | 8 | 1 |
| post-run | 18 | 24 | 24 |
| superseded | 13 | 6 | 6 |
| new-study | (in "superseded") | 12 | 12 |
| Total | 111 | 111 | 111 |

By section, rev b: REV register 11 done, 1 open, 4 post-run, 2 new-study. Section 1.2: 6 done, 1 post-run, 1
new-study. Section 2: 7 done, 1 post-run. Claims: 20 done. Section 5: 10 done, 1 superseded. Section 6.1: 5 done, 1
post-run. Entry threats: 17 post-run, 3 superseded. Priorities: 7 new-study. Sections 10/10A: 9 done, 2 superseded,
2 new-study.

Moved to done tonight (7): REV-09, 2.1-b, 2.1-c, 2.1-d, 10A.4-4, 10A.4-6, and 10.5-6 (research part; the owner's
answer is still owed).

The 1 open row: REV-16 (only the P019 cell; the cut waits for X06).

In progress tonight (2 rows): REV-11 and REV-14. The red team and the TR sync are also running; they map to no single
row (the TR sync carries the TR side of REV-04, REV-09, Figure 2 and P019).

Blockers. No run blocker. For X06 the remaining research blockers are REV-11, REV-14 (register cost per cell),
REV-13 (steps run or disposed), REV-17 (rerun), 2.1-e and the entry rows. 10.5-6 needs the owner's answer (XC-28),
not research work. REV-16 is no longer an X06 blocker: XC-26 is recorded (523bef346). REV-09 is on no list.

## 11. Doable now (doc-only, no RC1 outputs, no frozen or registered file)

None of these touches frozen.json, multiplicity_registry.json, experiments-r6.md, claim-table-rules.md,
v2/decision-rules.md, freeze.py, paid-supplement-draft.md, rp031-protocol.md, deviations.md, v2/deviation-log.md,
v2/reproduction-rules.md, study400-funding-triggers.md or amendments 001-004.

Rev a items closed tonight: 1 (627cbad30, 0ff3208ee), 2 (627cbad30), 3 (a92c80330, 0ff3208ee), 4 (a92c80330,
0ff3208ee), 5 (DOI a769c746b; count 113 4b1009bb1), 6 (fbc7afa15), 7 (4b1009bb1), 8 (fbc7afa15). All eight are done.

Remaining do-now list:

1. **REV-16: the P019 cell.** Read `paper/exp/x8-results.json` near :2152 (read-only) and say which failure code the
   cell carries. If no committed file records it, drop "(one X8 cell, prompt P019)" at MS:292 and MS:386, or keep it
   and say so in rev16-pipeline-diagram.md section 4.
2. **REV-17: record both pre-steps in RV.** RV:354-355 and RV:546 still list "the DOI not checkable offline", and
   RV:546 still names "the 113 vs 115 count". Record a769c746b (concept 8329764, version 8329765, no fix) and
   4b1009bb1 (113 is right).
3. **MS wording pass on W2.** MS section 10.3 now says twice that the direction of the bias is unknown (flagged in
   rev-integration-log-1.md, W2). Cut one.
4. **REV-12 proposals R12-M1..M7.** Apply to MS (optional wording, 781f6bced), merged with the TR sync if it touches
   the same lines.
5. **Commit and re-check tonight's running work.** When each file commits, re-check its row: REV-11
   (rev11-limitations-register.md, rev11-fill-sheets.md), REV-14 and the NS fold (study400-exploratory-design.md,
   study400-readiness.md, rev14-new-study-protocol-draft.md, r14-brief-authoring.md), the red team, and the TR sync
   (technical-report.md, tr-rev-sync-log.md).
6. **10.5-6: send the XC-28 question to the owner through the PM** (xc28-literature-scope-question.md, fbc7afa15).
   Research only relays it; the answer is the owner's.

Not doable by a doc-only agent now: REV-01 `neto2026.pdf` (owner); REV-10 oracles and REV-13 independent group (Round
8 engineering, new study); NS-10, NS-13 and NS-15 acceptance (owners, PM); REV-15 packaging line (engineering-owned
fixture file); the REV-16 cut itself (after X06, XC-31); trackA-commands O1-O4, O6 (lead runs on dev fixtures); the
10.5-6 answer (owner).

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

## 13. Change log

Rev b (this version, against 4b1009bb1). Old values are those of rev a (cf7ef13e3, checked at a0c1cff24).

| Row | Rev a | Rev b | Commit |
|---|---|---|---|
| REV-04 | done; 6b2069231, 687eda93a; MS Table 7 (MS:642), limitation 17 (MS:1088) | done; final flow table and MS Table 7 by arm (MS:704), limitation 17 (MS:1165) | f68336317, 0ff3208ee |
| REV-06 | done; MS edit described as uncommitted | done; leftovers committed | 084b19890 |
| REV-07 | done; Okuda and Jo DOI 1cb810f3d | done; DOI confirmed in DataCite | a769c746b |
| REV-09 | open; (a) rule and bounds only in rev09 sections 5-6; (b) two unreviewed links not traced | done | 627cbad30, 0ff3208ee |
| REV-10 | new-study | new-study; section 6 map, 9 gaps | e9ef97f94 |
| REV-11 | post-run | post-run; in progress tonight | uncommitted |
| REV-12 | done; MS limitation 16 (MS:1082) | done; per-metric register; R12-M1..M7 proposed; MS:1159 | 781f6bced |
| REV-13 | post-run; Now: partly (O5, O7, O8) | post-run; status note; O5, O7, O8 closed in writing; Now: no (O1-O4, O6 lead runs) | e9ef97f94, e1a3f60dc, 4b1009bb1 |
| REV-14 | post-run | post-run; in progress tonight | uncommitted |
| REV-15 | new-study | new-study; new-study manifest | e9ef97f94 |
| REV-16 | open; XC-26 listed as 6 open; X06 yes; Figure 1 MS:211; Table 2 MS:364; Now: partly (RV item 22) | open (P019 only); XC-26 recorded; RV item 22 placement plan; Figure 2 added; P019 relabelled; X06 no; Figure 1 MS:227; Table 2 MS:380; Now: yes (P019) | 523bef346, f852632a8, 0ff3208ee, fbc7afa15 |
| REV-17 | post-run; pre-steps "the 113 vs 115 narrowing count" and one DOI open; Now: partly (count, DOI) | post-run; count settled at 113; DOI done; recheck and W1-W5 done; Now: partly (RV note) | e1a3f60dc, a769c746b, 0ff3208ee, 4b1009bb1 |
| REV-18 | done | done; refreshed by rev b | - |
| 1.2-1 | done; bc2552cc3 | done; adds 084b19890 | 084b19890 |
| 1.2-3 | done; MS:642, MS:625 | done; MS:704, section 5.8 | f68336317, 0ff3208ee |
| 2.1-b | open | done | 627cbad30, 0ff3208ee |
| 2.1-c | open | done | 627cbad30, 0ff3208ee |
| 2.1-d | open | done | 627cbad30, 0ff3208ee |
| 5.1-a | done; further edit uncommitted | done; committed, W1 applied | 084b19890, 0ff3208ee |
| 5.1-b | done | done; adds 084b19890 | 084b19890 |
| 5.3-a | done; Figure 1 MS:211, Table 2 MS:364 | done; Figure 2 MS:458 added | f852632a8, 0ff3208ee |
| 5.4-b | done; MS:642, MS:625-630 | done; MS:704, section 5.8 | f68336317, 0ff3208ee |
| 5.5-a | done; MS:886, MS:768 | done; MS:956, MS:838 | 084b19890 |
| 10.5-6 | open; Now: partly (draft the owner question) | done (research part); owner answer owed (XC-28); Now: no | fbc7afa15 |
| 10A.4-4 | open | done | a92c80330, 0ff3208ee |
| 10A.4-6 | open | done | a92c80330, e1a3f60dc, 0ff3208ee |
| Counts | 61 done, 8 open, 24 post-run, 6 superseded, 12 new-study | 68 done, 1 open, 24 post-run, 6 superseded, 12 new-study | - |
| Blockers | REV-16 needs XC-26; 10.5-6 open research work | REV-16 off the X06 list; 10.5-6 owner answer only | 523bef346, fbc7afa15 |
| Do-now list | 8 items | 6 items; all 8 rev a items done | - |
| Rev a item 5 and REV-17 wording | "the 113 vs 115 narrowing count" as an open pre-step (rev a lines 68 and 257) | 113 is the correct count; 114 and 115 explained | 4b1009bb1 |

Line numbers of unchanged rows outside MS sections 5.8, 8 and 3-4 (for example 10A.4-3 and 10A.4-5) were not
re-read for rev b.

## 14. 2026-12-10 status (appended about 12:15 EST; rev b above is unchanged)

Source: agents-1210b/b73-rev-status.md section 5. Each line names the stale rev b text and what overtook it. Commits
checked with `git log -1` on research/paper. Outcome-blind: no RC1 result field read.

- **S1, REV-12 row (section 2).** "Proposals R12-M1..M7 not yet in MS" is stale: R12-M1..M6 are in MS (1fa3c8e6e).
  R12-M7 (reporting rules for the RC1 post-run slots) was left out by instruction (rev-integration-log-2.md:22) and is
  applied with the REV-11 fills.
- **S2, REV-17 row and do-now item 2 (section 11).** RV now records the DOI (a769c746b) and the settled count 113
  (c6a7fb436, 0ec50cbd9). Item 2 is done. The REV-17 rerun on the filled MS and TR (XC-25) stays post-run.
- **S4, REV-11 and REV-14 "in progress tonight" (sections 2, 10, 13) and do-now items 3-5 (section 11).** The work
  committed: REV-11 closeout bbaccd5ef and MS integration 9a18dc237; new-study fold 38e72d300; TR sync cac7e9db4; red
  team fd0438a9a; R12-M1..M6 1fa3c8e6e (W2 merged). The mark "in progress tonight" no longer applies to any row; REV-11
  and REV-14 keep their base status post-run.
- **S7, REV-14 row.** The design named there, study400-exploratory-design.md rev b, is superseded by b19 v2, b47 rev 2
  (eb3e521dd) and the 13.R4 arms P, P+ and T.
- **S8, do-now item 6 (section 11).** The XC-28 question is in the owner packet (agents-1210b/b42 item 13, 0bde4ae8d),
  answer due at X06. Nothing is left for research to send.

Also checked: **do-now item 1 (REV-16, P019).** `paper/exp/x8-results.json:2152` is the P019 prompt descriptor only
(baroque, minor, tempo 84, tonic_pc 9); the file records no per-cell failure code. It agrees with the parenthesis:
claude-direct-mgl has 56 recorded cells and 54 accepted (`inputs_coverage`), and its seed-2026 plan list has no P019
or P023 file. The failure code is in a committed review record: `archive/review-wave2/pl.md:62-64` gives the Claude
direct cell P019, seed 2026, final-turn `mgl.compile.engine_failed` ("bass range must span at least an octave"). The
parenthesis at MS:293 and MS Table 2 row 3 is right; the manuscript wording is left to the manuscript editor.
