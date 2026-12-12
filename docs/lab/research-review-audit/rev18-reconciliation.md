# REV-18: the advisory review reconciled with the owner's decisions (research, 2026-12-09)

REV-18 is the last item in the action register of [../research-review.md](../research-review.md), section 8. It asks
for three things:
- reconcile the advisory review with the owner's decisions;
- no duplicate agents and no active ledger changes;
- blockers reported apart from limitations.

This note does that for every recommendation in the review. It changes nothing else. No ledger, registration, spec,
grade, manuscript or MG/RP id was touched. Nothing was built or run. out/ and the holdout were not searched or opened.

## Pins

| What | Commit |
|---|---|
| research/paper (this note, the review, the audit files) | 846c44e55 |
| origin/main (steer.md, CLAUDE.md) | 07a97733e |
| origin/round8/refactor (Round 8 master plan, section 1.1 policy and OD-R8 table) | 73926b254 |
| origin/main (Round 8 master plan, sections 1-2) | 07a97733e |

## 1. The owner decisions that govern

| Code | Decision | Source |
|---|---|---|
| G1 | The RC1 runs (freeze 3190b5597) are exploratory. They feed an internal paper that is never submitted. RC1 is never pooled as confirmatory evidence. | Owner rulings 12:05 and 12:19 EST, quoted in [../round7/baseline-readiness-note.md](../round7/baseline-readiness-note.md); OD-R8-7; Round 8 plan section 2.1 ("Internal RC1 exploratory research, not for submission"). |
| G2 | Certificates A, B and C are replaced by the lighter check: candidate gate, three green CIs, research's baseline-readiness note, PM GO, freeze. | OD-R8-3; baseline-readiness-note.md (title and verdict). |
| G3 | The holdout stays sealed. The MG-776 holdout entries are skipped, so E43 and E63 are not_run / holdout_sealed. | OD-R8-1; baseline-readiness-note.md, condition C1 and Addendum 2. |
| G4 | Round 8 is the reengineering. It starts after the freeze, beside the paid runs. RC1 registrations and freeze rules no longer bind the active tree after closeout. | OD-R8-14, OD-R8-16; Round 8 plan section 1, items 1-3. |
| G5 | Documentation is cut to about 8-12 topic files (12-14 with root files, at most 39). History lives in Git. | Round 8 plan section 1.1, policy A; section 1, item 5. |
| G6 | A new peer-reviewed study follows the reengineering, on a 400 USD cap, with its own protocol and approval. | OD-R8-8; Round 8 plan section 2.3; policy F. |
| G7 | REV work is paused after REV-17. REV-03/12/15/16 and the post-run items wait. | [../agents/research-lead.md](../agents/research-lead.md), state at 2026-12-08. |
| G8 | Research reports to the PM. The Dec 8 one-session rule was superseded on 2026-12-09 at about 17:30 EST by the owner's "resume full working with 6 to 8 agents" (research session): doc-only agents, no builds or tokens during the runs. | CLAUDE.md research section (research/paper 44a8f02ea). |
| G9 | Until closeout, steer.md sections 8-10 still set roles for the RC1 window: the PM coordinates, no new MG/RP ids from the review. | steer.md (origin/main), sections 9-10. |

## 2. How items are classified

- **Status.** done (with file or commit); done, superseded form; superseded (by a G code); post-run (needs RC1 outputs);
  open.
- **Blocker.** It stops a run of record or the RC1 closeout (X06). Under G1 the closeout needs: the run inventory with
  denominators and failures, the internal paper, the candidate-study register and the closeout record (Round 8 plan
  section 2.1).
- **Limitation.** It must be disclosed in the internal paper, or carried into the 400 USD study design. It stops
  nothing.

## 3. Action register REV-01 to REV-18

| ID | Status | Evidence | Governing decision | Class |
|---|---|---|---|---|
| REV-01 | done | [rev01-archive-reconciliation.md](rev01-archive-reconciliation.md), rev01-link-ledger.csv (research/paper:docs/lab/research-review-audit/rev01-link-ledger.csv): 868 PDFs hashed, 392 links located, 0 unavailable. Cache summary rerun (SOURCES.md at badcabdb4: 619 hash-verified). The empty `neto2026.pdf` in MG-doc is the owner's to fix. | G7 | Limitation |
| REV-02 | done | [rev02-source-audit.md](rev02-source-audit.md), [rev02-link-verdicts.csv](rev02-link-verdicts.csv): all 392 counted links read at the cited source. Corrections applied; indirect links 179 to 196. | G7 | Limitation (AI-assisted audit, not external review) |
| REV-03 | done, superseded form | [../round7/baseline-readiness-note.md](../round7/baseline-readiness-note.md): minimums 1-4 and 7 on the candidate, C1-C3 confirmed on freeze 3190b5597, registration files byte-identical, holdout sealed. Track C in [../round7/equivalence-review-2026-12-08.md](../round7/equivalence-review-2026-12-08.md). | G2, G3 | Neither (conditions C1-C3 hold) |
| REV-04 | open | First pass in research-review.md 10B: the flow 229/183/46 and the repair-turn difference are stated and checked. The split 48/77/58 cannot be re-verified: the raw MG-286 record is gone. The X38 corpus is a new sample, not a restore. | G1 | Limitation |
| REV-05 | done | rev05-manuscript-edits.json (research/paper:docs/lab/research-review-audit/rev05-manuscript-edits.json): 40 edits. | G1, G7 | Limitation |
| REV-06 | open | The manuscript title and abstract still present a paper for review. G1 needs the reframe to an internal exploratory report, with answered and deferred questions apart. | G1, G4 | **Blocker (closeout)** |
| REV-07 | done | rev07-matrix-check.csv (research/paper:docs/lab/research-review-audit/rev07-matrix-check.csv), rev07-manuscript-edits.json (research/paper:docs/lab/research-review-audit/rev07-manuscript-edits.json): 134 of 139 cells verified. The Okuda and Jo DOI is not settled. | G7 | Limitation |
| REV-08 | done | [rev08-toulmin.json](rev08-toulmin.json), rev08-manuscript-edits.json (research/paper:docs/lab/research-review-audit/rev08-manuscript-edits.json): 80 records, 5 reasons labelled background, 527 contrary entries checked. | G7 | Limitation |
| REV-09 | open | Directness is now separate (REV-02). Not yet written: why indirect links count despite the search design, and the 392 count against the 120-300 bounds. | G1 | Limitation |
| REV-10 | superseded (RC1) / open (new study) | RC1 registrations are not changed (G1). Treatment fidelity, independent oracles and negative controls go into the 400 USD design and the Round 8 oracle work. | G1, G6 | Limitation |
| REV-11 | post-run | Report E02, E29, E31, E39 and every other entry with actual outcome and n; E43 and E63 as not_run / holdout_sealed. | G1, G3 | **Blocker (closeout)** |
| REV-12 | open | Metric documentation (what each measures, invariance, unknowns, format loss). Paused under G7. | G1, G7 | Limitation |
| REV-13 | superseded (RC1) / open (new study) | Track C done (equivalence review). Track A and B are not needed for an internal exploratory record; the T017 rebuild shows the build is not byte-reproducible, so the bin-root bytes are the only identity. Independent-host reproduction moves to the new study. | G1, G6 | Limitation (same-machine repeatability only) |
| REV-14 | open | [../round7/study-draft.md](../round7/study-draft.md) is a draft. The closeout needs the candidate-study register; full protocols follow the reengineering. | G4, G6 | **Blocker (closeout)** for the register; protocols are not |
| REV-15 | superseded (RC1) / open (new study) | Nothing from RC1 is published (G1). Raw outputs go to private MidiGenesis-out (OD-R8-2). A legal artifact manifest is owed for the new study only. | G1, G6 | Limitation |
| REV-16 | open | The main-paper / technical-report split is replaced by the internal paper plus the doc cut. The architecture figure and acceptance flow table remain useful. | G1, G5 | Limitation |
| REV-17 | open | [rev17-findings.csv](rev17-findings.csv), rev17-edits.json (research/paper:docs/lab/research-review-audit/rev17-edits.json): first pass done. Still open: "which MIDI cannot represent" unqualified (3 places in manuscript.md), C17 years 2018-2021 vs 2018-2022, Okuda and Jo Zenodo id. SCoRe, Tan and Angermeir are now checked and fixed ([rev17-remaining-checks.md](rev17-remaining-checks.md)). Rerun after the internal rewrite. | G1, G7 | Limitation |
| REV-18 | done | This file. | G8, G9 | Neither |

## 4. Section 1.2: why major revision

| # | Request | Status | Governing | Class |
|---|---|---|---|---|
| 1.2-1 | Separate answered and deferred questions | open (REV-06) | G1 | Blocker (closeout) |
| 1.2-2 | Novelty as integration; name closest prior art | done (REV-07) | G7 | Limitation |
| 1.2-3 | X8 conditioned on acceptance; flow table | open (REV-04) | G1 | Limitation |
| 1.2-4 | Adjacent-domain evidence; counts are not support | done (REV-02, REV-08) | G7 | Limitation |
| 1.2-5 | By-construction tests; independent evaluation | superseded for RC1, open for new study (REV-10) | G1, G6 | Limitation |
| 1.2-6 | Full-text audit unfinished; AI-assisted review | done for counted links (REV-01, REV-02); full corpus see section 10 | G1, G7 | Limitation |
| 1.2-7 | Migration before freeze; equivalence evidence | done, superseded form (REV-03) | G2 | Neither |
| 1.2-8 | Not independently reproduced; lawful release | superseded (REV-13, REV-15) | G1, G6 | Limitation |

## 5. Section 2: evidence inventory and argument structure

| # | Request | Status | Governing | Class |
|---|---|---|---|---|
| 2.1-a | Restore cache, verify downloads, regenerate source report | done (REV-01; SOURCES.md badcabdb4) | G7 | Neither |
| 2.1-b | State the operative rule for counting indirect links | open (REV-09) | G1 | Limitation |
| 2.1-c | 392 links vs the 120-300 bounds | open (REV-09) | G1 | Limitation |
| 2.1-d | Status of the two unreviewed links | open (REV-09; not traced in the audit files) | G1 | Limitation |
| 2.1-e | Regenerate the final audit's older counts | open (REV-17 rerun) | G1 | Limitation |
| 2.2 | Track shared datasets, authors and baselines, not DOIs | done (REV-08 dependence flags) | G7 | Limitation |
| 2.3-a | Break the C01/C03/C20 cycle into (a)-(e) | done (REV-08 classes; REV-05 wording) | G7 | Limitation |
| 2.3-b | Toulmin record for every reason; no filler | done (REV-08) | G7 | Neither |

## 6. Section 3: the twenty claims

Each claim block asks for narrower wording now and for new tests later. The wording part is done through REV-02,
REV-05 and REV-08. The test part is future study design (G6); RC1 registrations are not changed (G1).

| Claim | Wording / evidence | Requested tests | Class |
|---|---|---|---|
| C01 | done (REV-02/05/08; MusicConstraintBench caveat) | new study (section 7 priority 1) | Limitation |
| C02 | done | new study | Limitation |
| C03 | done; C03-R4 background | new study (priority 2) | Limitation |
| C04 | done; grade vs construct gap to state with the E47 result | post-run + new study (priority 3) | Limitation |
| C05 | done | new study (priority 4) | Limitation |
| C06 | done | post-run (E29) + new study | Limitation |
| C07 | done; direct support is SeraEdit alone | new study | Limitation |
| C08 | partly: "MIDI cannot represent" still unqualified 3 times | open (REV-17) | Limitation |
| C09 | done | new study | Limitation |
| C10 | done ("offline by default" is design plus tests) | post-run (E15) | Limitation |
| C11 | done | new study | Limitation |
| C12 | done (C12-R3 rests on provider docs) | none | Limitation |
| C13 | done; C13-R4 background | post-run (E59, E43 not run) + new study | Limitation |
| C14 | done; X7 null kept | none | Limitation |
| C15 | done | new study | Limitation |
| C16 | done | post-run (E03 ENERGY) | Limitation |
| C17 | partly: claim text 2018-2021 vs R1 2018-2022 | open (REV-17) | Limitation |
| C18 | done | post-run (E31 not_estimable) | Limitation |
| C19 | done | none (no legal claim) | Limitation |
| C20 | done; "repeatable on one build" | superseded (REV-13) | Limitation |

Status for each row: done for wording, except C08 and C17, which are open.

## 7. Section 5: manuscript and experiment review

| # | Request | Status | Governing | Class |
|---|---|---|---|---|
| 5.1-a | Shorter title; abstract leads with the problem | open (REV-06) | G1 | Blocker (closeout, as part of the reframe) |
| 5.1-b | Split answered and open question | open (REV-06) | G1 | Blocker (closeout) |
| 5.1-c | "Repeatable on one build", not "reproducible" | done (REV-05) | G7 | Limitation |
| 5.1-d | Planner is pretrained; note-level PATCH escape | done (REV-05) | G7 | Limitation |
| 5.2 | Main-text novelty matrix; scoped "not found" | done (REV-07) | G7 | Limitation |
| 5.3-a | One pipeline diagram with units per boundary | open (REV-16) | G1, G5 | Limitation |
| 5.3-b | Chronology and provenance for the final pack | done for RC1 (freeze record 3b30d4a9b, release manifest cddd8b152, operator log); historical X1-X8 compiler identity stays "not recorded" | G1 | Limitation |
| 5.4-a | X1-X8 reporting rows | done in the manuscript (REV-05 wording; X7 null kept) | G7 | Limitation |
| 5.4-b | X8 denominators and failure classes | open (REV-04) | G1 | Limitation |
| 5.5-a | Main negative result beside the positive one | open (REV-06) | G1 | Limitation |
| 5.5-b | No venue chosen by expected reviews; no submission yet | superseded (G1: never submitted; G6 for the new study) | G1, G6 | Neither |

## 8. Section 6: freeze and migration

### 8.1 Gate questions

| # | Question | Status | Evidence | Class |
|---|---|---|---|---|
| 6.1-1 | Registrations, multiplicity and rules unchanged; deviations explicit | done, superseded form | readiness note row 4; deviation logs append-only, rows 32-34 owner-approved | Neither |
| 6.1-2 | Real-shaped fixtures for every migrated field | done, superseded form | equivalence review (14 rows pass); readiness note N5 | Neither |
| 6.1-3 | Old/new methods at ties, tiny n, missingness, RNG | done, superseded form | equivalence review; MG-976..982 mutation proofs, recorded at gate MG-963 | Neither |
| 6.1-4 | Renames do not change an estimand | done | equivalence review: D3 accepted, D21 declined, D16 seed off the registered lists | Neither |
| 6.1-5 | Tracks A, B and C reported apart | Track C done; A and B superseded (REV-13) | G1, G6 | Limitation |
| 6.1-6 | Evidence record pins source and builds | done | readiness note Addendum 2 and T017 section | Neither |

### 8.2 Entry threats

All rows are disclosures in the internal paper. None stops a run. The PM's run-readiness matrix
([../round7/run-readiness-matrix-2026-12-08.md](../round7/run-readiness-matrix-2026-12-08.md)) holds the per-entry
pre-run conditions.

| Entry | Status | Governing | Class |
|---|---|---|---|
| E02 floor, partial ablation | post-run | G1 | Limitation |
| E03 ENERGY | post-run | G1 | Limitation |
| E04/E32 planted labels; E32 part 2 not run | post-run | G1 | Limitation |
| E05/E06/E08 fault-model scope | post-run | G1 | Limitation |
| E10 equal budget, same proxy | post-run | G1 | Limitation |
| E15 poll coverage; FZ-08 recheck | post-run (FZ-08 is a per-entry hold only if unresolved) | G1, G9 | Limitation |
| E17 24-song scope, variants exploratory | post-run | G1 | Limitation |
| E29 tied pairs, effective n | post-run | G1 | Limitation |
| E31 not_estimable, B = C | post-run | G1 | Limitation |
| E39 coverage, default mixed | post-run | G1 | Limitation |
| E43 power, stratum M | superseded: not_run / holdout_sealed | G3 | Limitation |
| E44 24 clusters, not 480 units | post-run | G1 | Limitation |
| E47/E50 checker, not live LLM | post-run | G1 | Limitation |
| E51/E52 reference status, no `as` arm | post-run | G1 | Limitation |
| E59 composite parity, controls | post-run | G1 | Limitation |
| E63 parser-only margin | superseded: not_run / holdout_sealed | G3 | Limitation |
| E64 format-loss list fixed before cell 1 | post-run (checked at closeout) | G1 | Limitation |
| E26 and artifact pack | post-run | G1 | Limitation |
| Holm family, p = 1 for missing, achieved power | superseded: RC1 p-values are exploratory | G1 | Limitation |
| RP-031 exploratory, cap 40 USD | post-run | G1 | Limitation |

## 9. Section 7: scientific priorities

All seven are inputs to the 400 USD study. None is authorized by this review. Each is a limitation of the RC1 paper
("not tested here") and a candidate for the register (REV-14).

| # | Priority | Status | Governing |
|---|---|---|---|
| 7-1 | Hybrid causal contrast (plan vs direct notes) | open, new study; policy F names B vs C native plus optional planner | G6 |
| 7-2 | Plan vs engine contribution | open, new study | G6 |
| 7-3 | Matched role comparison | open, new study | G6 |
| 7-4 | Grounding and repair vs resampling | open, new study | G6 |
| 7-5 | Metric validity with independent oracles | open, new study and Round 8 oracle work | G4, G6 |
| 7-6 | Artifact, interoperability, reproduction | open, new study (Round 8: real SMF1/DAW roundtrip) | G4, G6 |
| 7-7 | Album work | open, secondary | G6 |

## 10. Sections 10 and 10A: the full-text audit

| # | Request | Status | Governing | Class |
|---|---|---|---|---|
| 10.5-1 | Archive and index reconciled | done (REV-01) | G7 | Neither |
| 10.5-2 | All 547 paper files read | superseded: the paper folder is cut and rewritten (G5); the internal paper does not need it (G1) | G1, G5 | Limitation |
| 10.5-3 | Every counted and contrary link has a verdict | done (REV-02; REV-08 for 527 contrary entries) | G7 | Limitation |
| 10.5-4 | All 807 distinct PDFs read in full | superseded for RC1 (G1); targeted reading for the new study | G1, G6 | Limitation |
| 10.5-5 | Warrant and counterargument for every reason | done (REV-08) | G7 | Neither |
| 10.5-6 | Reconcile with owner direction; complete only if done or the owner accepts a narrower scope | done (this file); owner acceptance of the narrower scope still needed | G1, G7 | Limitation |
| 10A.4-1 | Directness per proposition | done (REV-02: 50 ratings changed) | G7 | Neither |
| 10A.4-2 | Four validity predicates; empty-plan control | open, new study | G6 | Limitation |
| 10A.4-3 | X1 unit and interval conditionality | open (manuscript note) | G1 | Limitation |
| 10A.4-4 | X2 preregistration ambiguity, deviation note | open (manuscript note) | G1 | Limitation |
| 10A.4-5 | Historical compiler identity "not recorded" | open (manuscript note); RC1 itself has MSVC 19.51.36260.0 recorded | G1 | Limitation |
| 10A.4-6 | Separate columns for the different hashes | done for links (rev01-link-ledger.csv); open in the manuscript | G1 | Limitation |
| 10A.5 | Next actions for REV-01/02/04/08/09/13 | as rows in section 3 | - | - |
| 10A.5 | Cleanup only through clean.md | superseded by the Round 8 documentation phase | G5 | Neither |

## 11. No duplicate agents, no ledger changes

- This note changes no ledger (`.autonomy/ledger.json` or `docs/lab/paper/ledger.json`) and no registration.
- It adds no MG or RP id and no new task. Open items go to the existing owners below.
- It ran as one read-only helper of the research session. G8 says research works without subagents; the research
  lead should confirm that this helper was in line with that rule.

## 12. Counts

111 recommendations in sections 3-10, by status: 43 done, 5 done in superseded form, 13 superseded, 18 post-run and
32 open. Rows marked "superseded (RC1) / open (new study)" count as superseded. Claim rows count by their wording
status. The 10A.5 pointer row is not counted.

## 13. Blockers and limitations

**Blockers.** None stops a run of record. Conditions C1-C3 are confirmed on freeze 3190b5597; they must keep holding
before each window. Three items block the RC1 closeout (X06):
1. REV-11: report every entry's actual outcome, n, failures and not_run (E43, E63) with denominators.
2. REV-06 (with 1.2-1 and 5.1-a/b): reframe the manuscript as the internal exploratory report.
3. REV-14: the candidate-study register for the 400 USD study.

**Limitations.** Everything else. The main ones for the internal paper:
- the X8 repair-turn split rests on a lost raw record (REV-04);
- same-machine repeatability only, not byte-reproducible builds (REV-13);
- no independent oracles or treatment-fidelity checks beyond the registered ones (REV-10);
- the literature audit covers the counted and contrary links, not the whole archive (section 10);
- the review is AI-assisted and internal, not external peer review.

## 14. Open items in priority order

| # | Item | Class | Owner |
|---|---|---|---|
| 1 | Keep C1-C3 and the per-run provenance step holding before each window | Run condition (holds now) | PM |
| 2 | REV-11: post-run outcome report with all attempts, n and not_run entries | Blocker (closeout) | Research |
| 3 | REV-06: internal-paper reframe, answered vs deferred questions, negatives beside positives | Blocker (closeout) | Research |
| 4 | REV-14: candidate-study register (protocols later) | Blocker (closeout) | Research |
| 5 | Owner acceptance of the narrowed literature-audit scope, and REV restart | Limitation | PM |
| 6 | REV-04: X8 limitation wording | Limitation | Research |
| 7 | REV-17 rerun after the rewrite, with C08 and C17 fixes and the unsettled ids | Limitation | Research |
| 8 | REV-09: counting rule, bounds and the two unreviewed links | Limitation | Research |
| 9 | REV-12: metric documentation | Limitation | Research |
| 10 | 10A.4-3/4/5: X1, X2 and compiler-identity notes | Limitation | Research |
| 11 | Which review and audit content survives the doc cut (G5) | Limitation | PM |
| 12 | REV-10 and 7-5: independent oracles and fidelity checks for the new study | Limitation | Engineering |
| 13 | REV-13: independent-host reproduction for the new study | Limitation | Engineering |
| 14 | REV-15: legal artifact manifest for the new study | Limitation | Research |
| 15 | REV-16: architecture figure and flow table | Limitation | Research |
| 16 | Empty `neto2026.pdf` in MG-doc | Limitation | PM (to the owner) |
