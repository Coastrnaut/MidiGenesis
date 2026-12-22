# Reviews of the research: one record

Status: DRAFT for the REV-16 consolidation. Research, 2026-12-09. This is file 8 of the 11 final research documents
planned in [../research-review-audit/rev06-16-internal-paper-plan.md](../research-review-audit/rev06-16-internal-paper-plan.md)
(section 6.1, row 8). It summarises every review of the research: the advisory review of 2026-12-07 and its
REV-01..REV-18 items, the follow-up audits, the literature red teams and the earlier review waves.

The working files named below will be deleted at the documentation cut. Each one is cited with the commit that holds
it, so it stays readable from git (`git show <sha>:<path>`).

This draft changes no ledger, registration, grade, claim, manuscript or MG/RP id. It was written from committed
files only. Pin: research/paper at 9515a2225.

Merge of 2026-12-09 (EST), at research/paper 741f97b05, under
[consolidation-map-addendum.md](../research-review-audit/consolidation-map-addendum.md): 15 settled working files
merged here. Into REV-06: `rev06-manuscript-edits.md`. Into REV-09: `rev09-narrowings.md`. Into REV-16:
`rev16-split-map.md`, `technical-report-assembly.md`. Into REV-17: `rev17-delta-check.md`, `rev17-leftovers.md`,
`rev17-leftover-fixes.md`, `rev17-remaining-checks.md`. Into section 4: `directness-disagreements.md`,
`uncounted-direct-ratings.md`, `track-c1-record-check.md`, `songwriter-guide-review.md`, `songwriter-guide-edits.md`,
`c05-c20-manuscript-edits.md`, `manuscript-fix-pass-2026-12-09.md`. Not merged yet: `doc-cut-decision-packet.md`
(merge last), `consolidation-map-addendum.md` (still in use until the cut). The source files stay until the cut. Deleted files stay in git history at the commits given in their rows. Log:
[reviews-merge-log.md](../research-review-audit/reviews-merge-log.md).

## How to read this record

- **Severity.** The advisory review graded its 18 items P0 (evidence or publication integrity), P1 (major scientific
  revision) and P2 (useful improvement). Most REV audits did not grade their own findings by severity. Where they did
  not, the findings are given as counts by verdict, and this is said.
- **Dispositions.** *Fixed* names the commit. *Deferred* names the id or the study it went to. *Rejected* gives the
  reason. *Open* names what is still owed. "Closed" alone is never used.
- **Superseded.** Some items were replaced by owner decisions of 2026-12-09: RC1 is exploratory and internal (G1),
  certificates became a baseline-readiness note (G2), the holdout stays sealed (G3), a new 400 USD study follows the
  reengineering backlog (G6). The G codes are those of
  [rev18-reconciliation.md](../research-review-audit/rev18-reconciliation.md), section 1.
- **AI-assisted.** Every review here was done by AI agents with a research-lead check. None is an independent human
  peer review.

## 1. Summary table

| Review | Sev. | Date | Main commit | Headline | Status at 9515a2225 |
|---|---|---|---|---|---|
| Advisory review | - | 2026-12-07 | 405628b32 | Major revision: a sound offline audit, not yet an answer to the comparative question | 111 recommendations reconciled in REV-18 |
| REV-01 | P0 | 2026-12-07 | f9df35020 | All 392 counted links located on hash-verified bytes; none unavailable | Done; 1 owner item |
| REV-02 | P0 | 2026-12-07 | 352245e48 | No link inaccurate, but 258 of 392 support their reason only in narrower words | Done; 1 item moved to REV-09 |
| REV-03 | P0 | 2026-12-08/09 | a1ceb76f6 | Freeze conditions C1-C3 hold on 3190b5597 | Done, superseded form (G2) |
| REV-04 | P0 | 2026-12-07/09 | 5a561c6e2, 6b2069231 | 19 of 27 X8 numbers verifiable; 6 rest on a lost raw record (2026-12-22: the Claude part was re-checked from a committed copy; the Qwen part stays lost) | Disclosure applied; limitation stays |
| REV-05 | P0 | 2026-12-07 | f01559fe7 | 40 manuscript narrowings; no comparative or quality overclaim left | Done |
| REV-06 | P1 | 2026-12-09 | bc2552cc3 | Manuscript reframed as an internal RC1 exploratory report | Closed 2026-12-12: applied; checked in the XC-25 and XC-27 reads |
| REV-07 | P1 | 2026-12-07 | 2cb5b5766 | Closest-work matrix 134 of 139 cells verified; no unsupported "first" | Done |
| REV-08 | P1 | 2026-12-07 | 325fa8624 | Toulmin record for 80 reasons: 5 are background, not support | Done |
| REV-09 | P1 | 2026-12-09 | 026197f34, ce69d9197 | 392 links, 317 works, 196 direct; only 23 links study LLMs on symbolic music | Mostly done; 1 item open |
| REV-10 | P1 | 2026-12-09 | bc2552cc3, 55b47fcd7 | RC1 outcomes are mostly scored by product code; oracles designed for the new study | RC1 gaps disclosed; study items placed in the reengineering backlog |
| REV-11 | P1 | 2026-12-09 | 2eb716696, a5ea7a526 | Limitations register for 42 entries, outcome columns empty until the runs end | Closed 2026-12-12: all 42 entries have an outcome (rev11-limitations-register.md) |
| REV-12 | P1 | 2026-12-09 | 3a90162ba | About 116 of 124 metrics have no construct-validity evidence | Disclosed; gaps go to CS-8 |
| REV-13 | P1 | 2026-12-09 | d34f99702, 32c168faf | The build is not byte-reproducible; Track C1 passes | C done; A and B post-run |
| REV-14 | P1 | 2026-12-09 | aa06b19fc, 7feede747 | 10 candidate studies ranked; CS-1 is the owner's primary | Closed 2026-12-12 for the closeout: each paid unit has a measured RC1 cost or "no RC1 measure" (candidate-studies.md 1.1.1) |
| REV-15 | P1 | 2026-12-09 | ee0addc63, c2ad026f7 | No secrets in fixtures; no source PDF is shared; 10 licence items | Open items listed |
| REV-16 | P2 | 2026-12-09 | 6fc06f539 | 11-file paper plan replaces the paper / technical-report split | Open (this draft is part of it) |
| REV-17 | P2 | 2026-12-08/09 | a620862bd | 150 findings, 59 edits; leftovers since fixed | Rerun after the rewrite owed |
| REV-18 | P2 | 2026-12-09 | c43505749 | No run blocker; REV-11, REV-06 and REV-14 block the closeout | Done |
| Directness follow-ups | - | 2026-12-09 | d4fd298fd, 7e01158d3 | 0 of 392 counted links disagree with REV-02; 10 uncounted ratings changed | Done |
| Literature currency sweep | - | 2026-12-09 | 9515a2225 | 56 new works; one partly contradicts C05 | Proposals, not yet dispositioned |
| Literature red teams RP-138..157 | - | 2026-12-03/05 | 921d3b78b | 18 claims narrowed, C04 conceded, C10 stands | Done; answers in the claim records |
| Earlier waves (RP-034..036, RP-176, RP-179, RP-180) | - | 2026-12-03/05 | see section 5 | Weak reject, then narrowing through three review waves | Done; historical |

## 2. The advisory review (2026-12-07)

- **Scope.** The whole paper: argument structure, 20 claims, 80 reasons, recorded results, the frozen evidence plan,
  source traceability and the migration for the experiments and the platform and tooling work. It did not build the project, open the holdout or read the private
  archive PDFs in full.
- **Commits.** Added 405628b32 (2026-12-07), extended bb1f1f2c8 (section 10A), last changed a620862bd (2026-12-08,
  progress record 10B). Review snapshots: research/paper 3009ae88e, engineering ca2413767, MG-doc 78819abaa.
- **Recommendation.** Major revision. The paper's demonstrated contribution is the offline deterministic realisation
  and audit of accepted plans. It does not answer the matched-budget comparative question.
- **Findings by severity.** 18 action items: 5 P0 (REV-01..05), 10 P1 (REV-06..15), 3 P2 (REV-16..18). Its sections
  1-10A hold 111 separate recommendations in all.
- **Dispositions (REV-18, c43505749).** Of the 111: 43 done, 5 done in a superseded form, 13 superseded by owner
  decisions, 18 post-run and 32 open. REV-18 found no run blocker and three closeout blockers (REV-11, REV-06,
  REV-14). Since then REV-06, the REV-04 disclosure and the REV-17 leftovers were applied (sections 3 and 4).
- **Working file.** `docs/lab/research-review.md` at a620862bd. The plan quotes it in full in this file at the cut.

## 3. REV-01 to REV-18

Working files are under `docs/lab/research-review-audit/` unless a path is given.

### REV-01: source archive reconciliation (P0)

- **Scope.** Pin both repositories, hash the archive, locate every counted link's source bytes.
- **Date, commit.** 2026-12-07, f9df35020. Follow-up 54927f996 (11 missing hashes recorded).
- **Findings (not graded).** 868 PDFs match `index.csv` on their bytes; 807 distinct contents, 58 duplicate groups,
  1 empty file (`neto2026.pdf`). All 392 counted links located: 363 exact in the archive, 18 exact outside it,
  11 single-edition checks. 0 unavailable.
- **Dispositions.** Fixed: 11 hashes recorded (54927f996); 22 works backed up to MG-doc (MG-doc 329ddc9); cache
  summary rerun (SOURCES.md at badcabdb4). The empty `neto2026.pdf` in MG-doc is
  marked unavailable (owner decision of 2026-12-12, about 13:05 EST (RP-757)); nothing cites it.
- **Headline.** Every counted link points at bytes that exist and match.
- **Working files.** `rev01-archive-reconciliation.md` (f9df35020), `rev01-link-ledger.csv` (352245e48).

### REV-02: source-level audit of every counted link (P0)

- **Scope.** Read all 392 counted links at the cited place; verdicts on finding, entailment, locator, numbers and
  directness. One AI auditor per claim, one lead spot-check per claim (20 of 20 agreed).
- **Date, commit.** 2026-12-07, 352245e48. Corrections a6f090f39. Reason narrowings 6b10a1e3a, cc44d8297,
  2e8329248.
- **Findings (not graded).** 357 accurate, 35 overstated, 0 inaccurate. 134 support their reason, 258 only in
  narrower words, 0 fail to support. 30 locators partly wrong, 2 numbers wrong, 50 directness ratings changed (179 to
  196 indirect). Reviewer objections for section 3: 85 confirmed, 17 partly, 4 not.
- **Dispositions.** Fixed: all record corrections (a6f090f39); 113 reason narrowings in the wording_log (114 entries
  carry the label, one of them the REV-05 C01-R1 edit; rev17-narrowing-count.md). Rejected as engineering tasks, with
  reasons: C12-R3 already fixed at 185e8261b, C10-R1 covered by E15, C03-R4 is a wording fix. Deferred to REV-09: the
  two links with no review.
- **Headline.** No link is wrong, but two thirds support their reason only in narrower wording.
- **Working files.** `rev02-source-audit.md` (352245e48), `rev02-link-verdicts.csv` (352245e48), `rev02-fixes-C01..C20.md`
  (a6f090f39).

### REV-03: freeze and migration check (P0)

- **Scope.** Freeze and migration under the owner-approved equivalence conditions; no-peek; the candidate SHA.
- **Date, commit.** 2026-12-08 (equivalence review 7528259ff), 2026-12-09 (baseline-readiness note a1ceb76f6, last
  aa7c44336).
- **Findings.** Minimums 1-4 and 7 met on the candidate. C1-C3 confirmed on freeze 3190b5597. Registration files
  byte-identical. Holdout sealed.
- **Dispositions.** Done in a superseded form: certificates A, B and C were replaced by the lighter check (G2).
  Open: C1-C3 must keep holding before each run window (PM).
- **Headline.** The frozen build is the registered one; nothing was peeked.
- **Working files.** `docs/lab/round7/baseline-readiness-note.md` (aa7c44336), `docs/lab/round7/equivalence-review-2026-12-08.md`
  (7528259ff).

### REV-04: X8 denominators after the raw-record loss (P0)

- **Scope.** X8 denominator flow, harness vs product repair, accepted-only selection; every X8 number checked against
  committed artifacts.
- **Date, commit.** First pass 2026-12-07 (5a561c6e2). Disclosure note 2026-12-09 (6b2069231). Applied to the
  manuscript in bc2552cc3 (R01-R11) and 687eda93a (lead edit L01).
- **Findings (not graded).** 27 manuscript numbers classed: 19 rest on committed files or git, 6 only on the raw
  MG-286 cells (the repair-turn split 48/77/58 and its arm split, the tool-call counts, the 125 within one turn), 2
  mixed. The raw MG-286 record was found missing on 2026-12-07 (deviation 23).
- **Dispositions.** Fixed: disclosures 4a-4i (bc2552cc3); the reproducibility sentence no longer claims a recompute
  that is impossible (687eda93a). Cannot be fixed: the 6 raw-only numbers stay unverifiable. The X38 corpus is a new
  sample, not a restore. This is a permanent limitation.
- **Headline.** X8's main counts hold on committed files; the repair-turn split could not be re-checked then (2026-12-22: the Claude part was, from a committed copy; the Qwen part cannot be).
- **Working file.** `rev04-x8-disclosure.md` (6b2069231).

### REV-05: claims mapped to evidence type (P0)

- **Scope.** Every claim sentence against its evidence type; no comparative, quality, privacy, originality or
  portability overclaim.
- **Date, commit.** 2026-12-07, f01559fe7 and ceb58382d.
- **Findings (not graded).** 40 manuscript edits: 22 carry REV-02 narrowings, 16 narrow overclaims, 2 add the
  MusicConstraintBench pooled-suite caveat.
- **Dispositions.** Fixed: 40 of 40 (same commits). Open: none.
- **Headline.** Novelty is scoped to the 16 compared systems; "offline by default" is design plus tests.
- **Working file.** `rev05-manuscript-edits.json` (ceb58382d).

### REV-06: primary question vs actual contribution (P1)

- **Scope.** Separate the answered and deferred questions; concise core narrative.
- **Date, commit.** 2026-12-09, bc2552cc3 (plan 6fc06f539).
- **Findings (not graded).** The title and abstract still presented a paper for review; G1 needs an internal
  exploratory report.
- **Dispositions.** Fixed: 22 edits (title, abstract, introduction, method, results 5.13 with empty RC1 slots,
  threats, limitations 15-17, "Claims not made", conclusion, reproducibility, AI statement, three appendices).
  Deferred to REV-16 and the doc cut: renumbering to the plan's 10 sections, evidence labels per paragraph, Figure 1
  and Table 1. Open: the closeout check (X06 item XR-07) and filling the slots after the runs (XR-22).
- **Headline.** The primary comparative question now passes to the 400 USD study.
- **Working file.** `rev06-manuscript-edits.md` (687eda93a). Merged here 2026-12-09.
- **Merged detail (`rev06-manuscript-edits.md`).** 35 edits in all, by id:
  - E01-E22 (REV-06, 22 edits): front matter 1, abstract 2, introduction 3, method 2, results 3 (with new 5.13 and
    its disclosure table), threats 2, limitations 1 (items 15-17), claims not made 1, conclusion 1, reproducibility
    statement 2, AI statement 1, appendices G.8, I.4, J.1 3. Fixed: bc2552cc3.
  - R01-R11 (REV-04 disclosures 4a-4i, 11 edits): 5.8 4, scope of X8 1, abstract 1, conclusion 1, 7.1 1, G.8 1,
    reproducibility statement 1, limitations 1. No number changed. Fixed: bc2552cc3.
  - L01 (reproducibility statement no longer claims an X8 recompute) and L02 (Section 3.8 blames our writer, not the
    SMF format; REV-17 leftover fix 4). Fixed: 687eda93a.
  - Not done in this pass, with dispositions: renumbering to 10 sections, evidence labels and Figure 1 deferred to
    REV-16, then done in the split (febaab8dd, 354e86c4b). Section 6 (blocked arms) left unchanged on purpose:
    which arms RC1 touches is a run result, so it belongs in the slots. REV-17 leftovers deferred, then fixed
    (1cb810f3d, 687eda93a). Items 32-34 named as main-only; item 35 added later (738e97a45). The X8 recompute
    sentence left open by REV-04, then fixed by L01.

### REV-07: closest-work matrix (P1)

- **Scope.** Table D1 and Section 2 against the archived source editions.
- **Date, commit.** 2026-12-07, 2cb5b5766.
- **Findings (not graded).** 139 cells: 134 verified, 2 overstated, 1 wrong, 2 not found.
- **Dispositions.** Fixed: 10 manuscript edits (2cb5b5766), incl. four scoped superlatives, the SeraEdit plan-path
  sentence, the ChatMusician edition. Fixed later: the Okuda and Jo id is the Zenodo concept DOI, now named with the
  version read (1cb810f3d). Open as limitations: the SeraEdit code and the ComposerX camera-ready are not in the
  archive.
- **Headline.** No unsupported "first"; the closest work is named with its edition.
- **Working files.** `rev07-matrix-check.csv`, `rev07-manuscript-edits.json` (2cb5b5766).

### REV-08: warrant and dependence audit of 80 reasons (P1)

- **Scope.** A Toulmin record for every reason; all contrary entries checked at source.
- **Date, commit.** 2026-12-07, 325fa8624; manuscript carry-over 1ce8b13c5.
- **Findings (not graded).** Classes: 58 external motivation, 22 design fact. Dispositions proposed: 30 keep, 45
  narrow, 5 background (C01-R3, C03-R4, C13-R4, C14-R4, C20-R3). 527 contrary entries: 461 accurate, 15 overstated,
  2 inaccurate, 49 not in the archive.
- **Dispositions.** Fixed: 55 reason narrowings (325fa8624), 11 manuscript edits (1ce8b13c5); the 15 overstated and
  2 inaccurate contrary entries in REV-17 scope B (a620862bd). Rejected: inventing new reasons for the 5 background
  ones (owner rule: four reasons per claim; grades frozen). They stay, labelled as background.
- **Headline.** Five reasons are true but do not support their claim, and they are now labelled so.
- **Working files.** `rev08-toulmin.json` (325fa8624), `rev08-manuscript-edits.json` (1ce8b13c5).

### REV-09: evidence separation and count targets (P1)

- **Scope.** Separate source counts, directness, version, transfer, design, uncertainty and disconfirming evidence;
  explain the count targets.
- **Date, commit.** 2026-12-09. Audit 026197f34; narrowings ce69d9197.
- **Findings (not graded).** 392 links from 317 works; 196 direct. 100 direct links are symbolic music; 23 links
  study LLMs on symbolic music. 163 of 282 empirical links record no uncertainty. 8 reasons have no direct work and 6
  meet the minimum only through background items. 11 protocol deviations named, incl. 392 links against the 120-300
  bounds (review and red-team rounds added links; the tool checks only the lower bound).
- **Dispositions.** Fixed: 12 reasons and the C12 claim now state their evidence type (ce69d9197; the commit says
  14 because the lists of 8 and 6 share C07-R3 and C09-R1); the bounds and the
  counting rule are explained (026197f34, section 5-6) and carried into the manuscript limitations (bc2552cc3). Open:
  the two links with no review (validation report, "Links without any review: 2") are still not traced.
- **Headline.** Weakest claims by direct evidence: C07, C09, C08, C19 and C03.
- **Working files.** `rev09-evidence-separation.md` and `.csv` (026197f34), `rev09-narrowings.md` (ce69d9197). The
  narrowings file is merged here 2026-12-09.
- **Merged detail (`rev09-narrowings.md`).** Scope: the 8 reasons with no direct work (C03-R4, C07-R3, C09-R1,
  C09-R4, C12-R2, C12-R3, C18-R3, C19-R1), the 6 padded reasons (C07-R1, C07-R2, C07-R3, C08-R1, C08-R3, C09-R1)
  and the C12 claim. 21 changes, all fixed in ce69d9197, each with a wording_log entry tagged "REV-09 narrowing":
  - 12 reason texts gain one sentence naming their status. Design rationale: C03-R4, C07-R3, C09-R4, C12-R2,
    C12-R3, C19-R1. Thin, one direct link: C07-R1, C07-R2, C08-R1, C08-R3. No direct link, outside music: C09-R1.
    Analogous only: C18-R3.
  - The C12 `revised_claim`: all counted evidence comes from outside music, so for music it is design rationale.
  - 8 argument-node edits: C03, C07, C08, C09, C12 (two), C18, C19.
  - No link, source, directness rating or count changed: still 392 links, 317 works, 196 indirect. The manuscript
    was not touched in that pass.

### REV-10: treatment fidelity, independent evaluators, controls (P1)

- **Scope.** What each RC1 entry can and cannot supply; a design for the new study's oracles, goldens, fidelity
  checks and controls.
- **Date, commit.** 2026-12-09. Note bc2552cc3; reengineering handoff 55b47fcd7, owner decisions 1ca16744c; S-6 goldens
  a3e01b71a.
- **Findings (not graded).** Four RC1 gap classes: most outcomes are scored by product code; no negative control in
  E09, E11, E17, E31 or the paid supplement; tool use and note-level lock application not checked; every planted
  label comes from project code. Twelve study items S-1..S-12.
- **Dispositions.** RC1: disclosed in the manuscript, no entry changed (G1). Deferred to the reengineering backlog: S-1 to MG-1037,
  S-3 to MG-1045, S-4 to MG-1049 and MG-1050, S-5 to MG-1047, S-8 to MG-1044 (with MG-1078), S-2 + S-7 to MG-1102,
  S-10 to MG-1103. Fixed: S-6 goldens G01-G21 (a3e01b71a). Rejected: S-12 option A (owner chose B: no export change;
  the locked-chord count stays product-only, labelled "not independently checked"); the chord-at-bar check in S-4
  (dropped). Open: S-9 and S-11 protocol clauses (research).
- **Headline.** RC1 cannot show independent measurement; the new study must.
- **Working files.** `rev10-fidelity-and-oracles.md` (bc2552cc3), `rev10-round8-handoff.md` (1ca16744c).

### REV-11: prespecified limitations with actual outcomes (P1)

- **Scope.** Report E02, E29, E31, E39, E43 and every other entry with its actual outcome and effective n.
- **Date, commit.** 2026-12-09. Register 2eb716696 (last aa7c44336); fill sheets a5ea7a526 (44 sheets).
- **Findings.** None yet: outcome columns are empty by design until verified result files exist.
- **Dispositions.** Open (post-run): fill all 42 entries; E43 and E63 not_run / holdout_sealed; E31 primary
  not_estimable; E32 part 2 not run.
- **Headline.** The limitations were written down before any result was seen.
- **Working files.** `rev11-limitations-register.md` (aa7c44336), `rev11-fill-sheets.md` (a5ea7a526).

### REV-12: what each metric measures (P1)

- **Scope.** Sensitivity, invariance, specificity, unknowns and format loss for every metric; no aesthetic inference.
- **Date, commit.** 2026-12-09, 3a90162ba.
- **Findings (not graded).** 124 metrics in 20 families. Every card says "diagnostic, not quality". 8 gaps, the main
  ones: about 116 metrics have no known-groups or invariance evidence; no outside reference material; chord-map,
  motif, energy and role metrics lose input in SMF; one declared relation contradicts its formula; two melody-line
  rules.
- **Dispositions.** Fixed: SMF losses stated in Section 3.8 (1cb810f3d, 687eda93a); metric limitations in the
  manuscript (bc2552cc3). Deferred: the gaps to candidate study CS-8 and the oracle work in the reengineering backlog.
- **Headline.** The metrics are diagnostics with untested construct validity.
- **Working file.** `rev12-metric-validity.md` (3a90162ba).

### REV-13: reproduction (P1)

- **Scope.** Track A (independent host), Track B (same commit, other OS), Track C (equivalence evidence), reported
  apart.
- **Date, commit.** Plan 2026-12-09, d34f99702 (last aa7c44336). Track C1 record check c094637f9; output
  `docs/lab/paper/v2/reproduction-C.md` 32c168faf.
- **Findings (not graded).** The T017 rebuild of 3190b5597 gives different bytes for 7 of 8 tool binaries, so the
  frozen bin-root bytes are the only identity. Track C1: pass, no hash differs, two record gaps: the MG-963 ledger
  entry cites run 20261209T185826Z on d477a5040, not the gate on the freeze commit; no committed record held the
  equivalence-report hash before this check.
- **Dispositions.** Fixed: C1 done. Superseded for RC1 (G1): an independent second host; it moves to the new study,
  with the byte-reproducible build item (F27 notes, no MG id). Open: XR-03 owner decision on the same-host Track A
  label; Tracks A1 and B2 after the window; the two C1 record gaps go to the PM.
- **Headline.** Same-machine repeatability only; the build is not byte-reproducible.
- **Working files.** `rev13-reproduction-plan.md` (aa7c44336), `track-c1-record-check.md` (c094637f9).

### REV-14: protocols for the new study (P1)

- **Scope.** Distinct matched-budget protocols for plan, seed, engine, roles and tools.
- **Date, commit.** 2026-12-09. Protocol draft aa06b19fc; register 7feede747; merged draft
  `docs/lab/paper/candidate-studies.md` 254e1ea0c.
- **Findings (not graded).** 10 candidates ranked by value per dollar. CS-1 (scoped vs whole-song regeneration) is
  the owner's primary, about 239 USD committed with CS-2 and an 80 USD reserve. 14 rejected designs.
- **Dispositions.** Rejected with reasons (register section 3): pooling RC1, choosing questions by RC1 p values,
  reusing RC1 prompts, seeds or files as units, product metrics or an LLM judge as primary, confirmatory listening.
  Open: RC1 cost per cell (XR-21); the owner's 11 questions; P08 reviewer approval before any output.
- **Headline.** The register exists; the protocol waits for the reengineering and the owner.
- **Working files.** `rev14-new-study-protocol-draft.md` (aa06b19fc), `rev14-candidate-studies.md` (7feede747).

### REV-15: legal artifact manifest (P1)

- **Scope.** Licences, permitted sharing, private archive exclusions; no source-PDF redistribution.
- **Date, commit.** 2026-12-09. Manifest ee0addc63; fixture scan c2ad026f7 (items 5, 6, 10); paper-package manifest
  c758d0b28.
- **Findings (not graded).** 10 open licence items. The scan found 0 real secrets, 0 personal e-mails or user names;
  1,412 lines with `C:/GIT` or `C:\GIT` paths; the Qt doc stubs are project-written; `xml.xsd` needs its W3C notice.
- **Dispositions.** Fixed: items 5 and 10 (no change needed). Open before any package: path clean-up, the W3C line in
  `SOURCE.md`, the optional Qt note. Open, no package effect while nothing is redistributed: items 1-4 (missing
  licence fields), 7 (MIDI Association documents), 8 (provider terms per key), 9 (MG-doc stays private).
- **Headline.** Nothing from RC1 is published; the package rules are written.
- **Working files.** `rev15-artifact-manifest.md` (ee0addc63), `rev15-fixture-scan.md` (c2ad026f7),
  `paper-package-manifest.md` (c758d0b28).

### REV-16: paper structure (P2)

- **Scope.** Main paper / technical report split, architecture figure, acceptance flow table, claims not made.
- **Date, commit.** 2026-12-09, plan 6fc06f539.
- **Findings.** The split is replaced by the internal paper plus the 11-file research set (G5).
- **Dispositions.** Fixed: "Claims not made" (bc2552cc3). Open: Figure 1, Table 1, the merges into the 11 files
  (this file and `candidate-studies.md` are drafts), and the doc-cut owner decisions (packet 73b2cdc54).
- **Headline.** One internal report and ten companion files replace about 939 research files.
- **Working files.** `rev06-16-internal-paper-plan.md` (6fc06f539), `lab-consolidation-map.md` (9ed129208),
  `doc-cut-decision-packet.md` (73b2cdc54), `rev16-split-map.md` (a20ebd4bc), `technical-report-assembly.md`
  (a60297e8e). The last two are merged here 2026-12-09.
- **Merged detail (`rev16-split-map.md`, a20ebd4bc).** A map only. It placed all 107 manuscript headings (manuscript
  at 51932a979, 2,709 lines) into a 10-section manuscript and a 12-section technical report, listed every
  cross-reference to renumber and the drift-test limits (`## 5. Results` line, no `r6:` markers, no `[@key]`
  citations). It recorded 7 reversible lead decisions, for example: related-work 2.1-2.6 moves whole to TR §1; the
  review-wave record (old 7.1) goes to TR §10 and later here; only the `# Appendices` preamble and J.1 are cut; the
  References list stays whole in the manuscript. Disposition: applied in the split, febaab8dd (2,739 to 1,061
  lines, 55 cross-references rewritten) and 354e86c4b (evidence labels, prior art, Figure 1, Table 2 inserted).
  Open: the full review-wave text in TR §10 is summarised in section 5.2 here, not yet merged in full.
- **Merged detail (`technical-report-assembly.md`, a60297e8e).** Log of the first `technical-report.md` draft:
  1,747 lines, 61 headings, text verbatim except 167 cross-reference changes on 160 lines. Input hash matched the
  map (CRLF working copy; the LF blob hash differs, and checks should use the blob). 12 choices where the map did not
  apply cleanly. Dispositions: duplicated related-work text (choice 1) merged later (4c1e5b487, 741f97b05); heading
  text, "this section" wording, the Appendix B heading, C.1-C.4 headings, mid-line splits, the Section 12 intro and
  map rows needing a reading (choices 2-8) fixed in a60297e8e; no omitted reference found (choice 9); TR §7 left as
  empty RC1 slots (choice 10); identifiers in TR §1 and §12 handled at the split (354e86c4b, "identifiers back to
  158"). Open: inputs outside the map (choice 12: `novelty-matrix.md`, `baseline.md` (merged into `technical-report.md`; the original is at b3a560b02), `exp/x8-results.md`, `v2/*`
  and others) each need a placement.

### REV-17: final citation, locator and number recheck (P2)

- **Scope.** Recheck after REV-02/05/07/08; keep each objection and its actual disposition.
- **Date, commit.** First pass 2026-12-08, a620862bd. Leftovers 1cb810f3d; SCoRe, Tan, Angermeir d97e22a0e (fixes
  applied 6ebfbb92d); leftover fixes 687eda93a and 7e01158d3.
- **Findings (not graded).** 150 rows: scope A 12 problems, scope B 35, scope C 2, scope D 101 disposition rows.
  Scope D traced 176 reviewer objections: 23 to a recorded disposition, 77 partly, 76 not (a pointer for each is in
  the CSV).
- **Dispositions.** Fixed: 59 edits (a620862bd); the three "MIDI cannot represent" phrasings and the C17 years
  (1cb810f3d, then 7e01158d3 for the last record); the SMF sentence now blames our writer, not the format
  (687eda93a); Okuda and Jo concept DOI (1cb810f3d); 7 record fixes for SCoRe, Tan and Angermeir (6ebfbb92d). Open:
  the rerun on the filled manuscript (XR-23). Settled: the 113 vs 115 narrowing count (rev17-narrowing-count.md, 113)
  and the DOI not checkable offline (rev17-doi-check.md, a769c746b: concept DOI 10.5281/zenodo.8329764 confirmed).
- **Headline.** Every found problem has a fix; a rerun after the rewrite is still owed.
- **Working files.** `rev17-findings.csv`, `rev17-edits.json` (a620862bd), `rev17-leftovers.md` (1cb810f3d),
  `rev17-remaining-checks.md` (d97e22a0e), `rev17-leftover-fixes.md` (687eda93a), `rev17-delta-check.md`
  (8b0f62aa0). The last four are merged here 2026-12-09.
- **Merged detail (`rev17-leftovers.md`, 1cb810f3d).** Three items from REV-18's open list:
  - (a) "which MIDI cannot represent": 3 manuscript phrasings now say a note-off cannot be paired unambiguously, and
    Section 3.8 gains one sentence on SMF plan-field loss. Fixed: 1cb810f3d (that sentence was later corrected by
    fix 4 below).
  - (b) C17 years: claim, R1 text, R1 entailment, R1 argument note and the outline now say "studies published
    2018-2023" (8 edits, 4 wording_log entries). Fixed: 1cb810f3d. The argument node C17.md was fixed in the same
    commit.
  - (c) Okuda and Jo: 10.5281/zenodo.8329764 is the concept DOI (DataCite); the reference now names version 8329765
    and both authors. Fixed: 1cb810f3d. No register key changed.
  - Left open then: SCoRe, Tan, Angermeir (closed by the next file) and the rerun (still open, XR-23).
- **Merged detail (`rev17-remaining-checks.md`, d97e22a0e).** The 3 sources with no MG-doc copy (findings rows 30,
  31, 47), checked against arXiv HTML, DataCite, Crossref and OpenAlex. SCoRe (arXiv 2409.12917): correct, numbers
  15.8% to 1.4% confirmed (Table 2). Tan et al. (arXiv 2612.00693): fix needed (missing bibliographic fields, locator,
  one run-count clause). Angermeir et al. (ICSE 2026): numbers and bibliography correct; locator gap. 7 fixes
  proposed: SCoRe limitations 1; Tan fields, locator, finding, limitations 4; Angermeir locator and limitations 2.
  Fixed: all 7 in 6ebfbb92d, with wording_log entries and `SOURCES.md` rebuilt offline. None of the three is cited
  in the manuscript.
- **Merged detail (`rev17-leftover-fixes.md`, 687eda93a).** Re-check of 1cb810f3d. Fixes 1-3 (overlap phrasings):
  verified, no change. Fix 4 (Section 3.8 blamed the format, not our writer): fixed in 687eda93a (lead edit L02).
  Fix 5 (one C17-R1 `must_answer` response still said 2018-2021): fixed in 7e01158d3. Open: read RP-001 (source
  S085) once the owner adds it, and confirm the SMF analysis against it. The check rests on the MIDI message layout
  and REV-12's loss table until then.
- **Merged detail (`rev17-delta-check.md`, 8b0f62aa0).** A REV-17-style check of the manuscript text changed on
  2026-12-09 (REV-06 E01-E22, REV-04 R01-R11, L01-L02). 170 sentences: 159 correct, 11 fix needed (6 substantive,
  5 minor). No new citation; no RC1 outcome stated. The 11 fixes:
  - 1-3 (overstated): the abstract, introduction and claims-not-made item 5 said no arm compared roles at a matched
    budget; paid supplement arm C vs arm D is such a contrast.
  - 4-6 (stale): deviation item 35 (pinned model id) missing from Section 4.5, SLOT G and the disclosure table.
  - 7 (overstated tense): "The RC1 runs used" a build, before the runs ended.
  - 8-11 (minor): E43 and E63 not run; a raw-only qualifier unmarked; limitation 16 blamed the SMF format; a date
    with no time zone.
  - Disposition: all 11 fixed in 738e97a45 (manuscript fix pass, section 4.6). Fix 7 changed rule: it cites the
    operator contract's environment check (a mismatch is `not_run`, `environment_mismatch`), not the older engineering master
    plan text.
  - Notes: fixes 1-3 also applied to the internal paper plan (cd15d9e4d). Open: at the next merge of main into
    research/paper, check for deviation items after 35. Open, wording only: the manuscript uses both "400 USD
    study" and "$400 study".

### REV-18: reconciliation with the owner's decisions (P2)

- **Scope.** Reconcile all recommendations with owner decisions; blockers apart from limitations.
- **Date, commit.** 2026-12-09, c43505749 (last 6ebfbb92d).
- **Findings.** 111 recommendations: 43 done, 5 done in superseded form, 13 superseded, 18 post-run, 32 open. No run
  blocker. Three closeout blockers.
- **Dispositions.** Done. Its open list is carried into section 6 below, updated to 9515a2225.
- **Headline.** Nothing stops the runs; three items stop the closeout.
- **Working file.** `rev18-reconciliation.md` (6ebfbb92d).

## 4. Follow-up audits (2026-12-09)

| Audit | Commit | Findings | Dispositions | Working file |
|---|---|---|---|---|
| Directness, claim JSONs vs REV-02 | d4fd298fd | 0 of 392 counted links disagree. 3 flagged uncounted links: RetryBench and MOODS should be indirect, SeraEdit stays direct | Fixed in the next audit; no count effect | `directness-disagreements.md` (d4fd298fd) |
| Uncounted-link directness | 7e01158d3 | 45 uncounted links rated REV-02 style. 10 changed: 8 direct to indirect, 2 indirect to direct. Rows 11, 24, 28 borderline | Fixed (7e01158d3). Counts unchanged: 392 links, 317 works, 196 indirect | `uncounted-direct-ratings.md` (7e01158d3) |
| Track C1 record check | c094637f9, 32c168faf | No hash mismatch. Two record gaps (see REV-13) | Gaps to the PM | `track-c1-record-check.md` (c094637f9) |
| Literature currency sweep, 2025-10 to 2026-12 | 9515a2225 | 56 new works from abstracts only. One partly contradicts C05. Qualifiers for C01, C04, C06/C13, C20. ARRANGE supports C07 and CS-1 | Open: none added yet; each needs a REV-02-style read before it counts | `lit-sweep-2026-12.md` (9515a2225) |
| Songwriter guide review and edits | 2eaf3e6a8, 344a6282a | 24 problems in `songwriter-guide.md` | Fixed: 24 of 24 (344a6282a) | `songwriter-guide-review.md`, `songwriter-guide-edits.md` |
| C05 and C20 manuscript edits | 9a074da35 | 8 text edits and 4 references (1 optional) for the narrowed C05 and C20 wording | Fixed (738e97a45); 3 optional items not taken | `c05-c20-manuscript-edits.md` (9a074da35) |
| Manuscript fix pass | 738e97a45 | 3 fix queues, 29 edits | 29 applied, 0 skipped | `manuscript-fix-pass-2026-12-09.md` (738e97a45) |

The files below were merged here on 2026-12-09. Each subsection keeps every finding and its disposition. Full text:
`git show <commit>:docs/lab/research-review-audit/<file>`.

### 4.1 Directness: claim JSONs against REV-02 (`directness-disagreements.md`, d4fd298fd)

- **Scope.** The `directness` value of every link in C01-C19.json against the REV-02 rating, prompted by the REV-09
  narrowings (RetryBench in C12-R3; MOODS and SeraEdit in C07-R3).
- **Findings.** Counted links: 0 of 392 disagree (369 in C01-C19). The flagged works are among 94 uncounted links
  (43 marked direct, 51 indirect), which REV-02 never rated. Of the 3 flagged: RetryBench should be indirect; MOODS
  borderline, lean indirect; SeraEdit is direct as marked. Side notes: 3 uncounted links differ from older
  pre-REV-02 reviews; 8 use a work REV-02 rates differently under another reason (not an error, since directness is
  per reason); 40 other uncounted direct links were never rated.
- **Dispositions.** RetryBench and MOODS set to indirect: fixed in 7e01158d3. SeraEdit: kept direct (rejected as a
  directness problem; its gap is scope, so it stays uncounted). The 3 side-note links and the 40 unrated links:
  rated in the next audit (7e01158d3). The 8 per-reason differences: rejected as errors (directness is rated per
  reason). Count effect: none.

### 4.2 Directness of uncounted links (`uncounted-direct-ratings.md`, 7e01158d3)

- **Scope.** 45 uncounted links rated by REV-02's rule: the 43 marked direct plus 2 side-note links marked
  indirect.
- **Findings.** 10 changed. Direct to indirect, 8: RetryBench (C12-R3), MOODS (C07-R3 and C07-R1), two C01-R3 links
  (verifiable rewards ABC; twelve-tone harness), Sears et al. 2017 (C02-R3), LLM Critics (C06-R4), Velardo et al.
  2016 (C19-R2). Indirect to direct, 2: Braga et al. IJCAI-25 (C03-R2), Aria-Structure (C13-R1). 35 kept, SeraEdit
  and MeloForm direct among them. Rows 11, 24 and 28 are borderline calls.
- **Dispositions.** Fixed: the 10 changes and MOODS's `directness_scope` text (7e01158d3), one wording_log entry
  each. Count effect: none (392 links, 317 works, 196 indirect). The same commit applied REV-17 leftover fix 5.
  Limit, open as a caveat: one AI reader, mostly from the record; only 8 links had a cached extract.

### 4.3 Track C1 record check (`track-c1-record-check.md`, c094637f9)

- **Scope.** The four records of the PM brief for XR-08: the freeze record (3b30d4a9b), the bin-root manifest
  (cddd8b152), the record pins in `v2/reproduction-rules.md`, and the post-freeze gate MG-769/20261209T213937Z on
  06b90be17. Committed files only. A record check, not a reproduction.
- **Findings.** Freeze record: pass (all hashes of committed files equal; 102 predecessor entries all pass; all 25
  revisions are ancestors of 3190b5597; 8 tool hashes agree with the manifest). Bin-root manifest: pass (46 rows;
  4 files have no other record). Record pins: pass. Gate record: pass for the chain (no build input after the
  freeze); its logs and the 2007/2007 and 921/921 counts are not in git. Commit chain: linear. No hash mismatch.
  Three gaps: (1) gate logs and counts rest on the ledger only; (2) XR-08 also names the MG-963 equivalence gate,
  which this pass did not check; (3) the XR-08 output file `v2/reproduction-C.md` did not exist yet.
- **Dispositions.** No custody finding. Gap 1: open as a stated limit (`v2/reproduction-C.md`, part 1). Gaps 2 and
  3: fixed in 32c168faf (`v2/reproduction-C.md`: MG-963 gate 200610Z hashes pass); that file found a new citation
  gap, open item 7 below (PM).

### 4.4 Songwriter guide review and edits (`songwriter-guide-review.md` 2eaf3e6a8, `songwriter-guide-edits.md` 344a6282a)

- **Scope.** Every command, flag, MGL keyword, engine, parameter, diagnostic and metric id in
  `docs/lab/songwriter-guide.md`, checked with `git grep` against the freeze 3190b5597 (no source diff to main).
  Quality claims traced to their lab source. No binary run.
- **Findings.** 24 problems. Wrong reference 2 (R1 stale Round 5 header; R2 link text to a missing file). Stale
  behaviour 12 (S1-S12, for example ENERGY ramps, VARIATION, DEVELOPMENT and CADENCE now generate; THEME can follow
  chords and switch per section; `chord_snap`; Lead-track merge; per-preset profiles; `theme_recurrence`; range
  codes). Unsupported quality claim 6 (U1-U6: no listening exists). Missing finding 3 (F1 key verdict passes C major
  on empty input; F2 tool loop limit, 6 of 6 cells in RP-031 stage 1; F3 two "composite" rankers). Missing route and
  consent rule 1 (C1). All names in the guide exist.
- **Dispositions.** Fixed: 24 of 24 in 344a6282a. 23 applied as written. S11 was first skipped (the proposed text
  said the rest of a prompt is unused, but the planner also uses a stated key and tempo); the research lead then
  applied a corrected text in the same commit.

### 4.5 C05 and C20 manuscript edits (`c05-c20-manuscript-edits.md`, 9a074da35)

- **Scope.** Places in the manuscript to carry the C05 and C20 wording narrowed by the literature sweep
  (`lit-sweep-integration.md`, c7f5935b6).
- **Findings.** C20: 6 edits (LLM results "not shown to be reproducible", not "not reproducible"). C05: 2 edits
  ("tool access by itself is not enough", from two preprints, Laban et al. and Rajesh et al.). Edit 9: 4 reference
  entries (Gond, Laban, Rajesh, Rover) and an optional fifth (Khatchadourian and Franco). Places checked and left
  unchanged: 5 for C20, 4 for C05; the songwriter guide needs no edit.
- **Dispositions.** Fixed: edits 1-8 and all 5 references in 738e97a45 (section 4.6). Not taken, optional: the J.3
  contrary-entry list, the I.3 tool sentence and the songwriter-guide sentence (the existing wording already
  matches the narrowed claims).

### 4.6 Manuscript fix pass (`manuscript-fix-pass-2026-12-09.md`, 738e97a45)

- **Scope.** Three queues applied to `manuscript.md` and to the matching passages of `technical-report.md`: REV-17
  delta fixes 1-11, C05/C20 edits 1-9, and experiments-discrepancies item 1 (X4 velocity wording). Matched on old
  text only.
- **Findings.** 29 applied (25 manuscript: 11 + 8 + 5 references + 1; 4 technical report), 0 skipped. 16 had no copy
  in the technical report, so nothing was needed there. Drift-test limits held before and after. Two choices
  differ from the queues: fix 7 cites the operator contract's environment check instead of the superseded engineering master
  plan wording; the Khatchadourian reference was placed in alphabetical order.
- **Dispositions.** Fixed: all 29 in 738e97a45. Not taken: the optional J.3 and I.3 items (section 4.5).

## 5. Literature red teams and earlier review waves

### 5.1 Literature red teams RP-138..RP-157 (2026-12-03 to 05)

- **Scope.** One blind, preregistered opposing literature search per claim, a selection audit and a verdict per
  reason. Rule: the argument must answer every red-team finding.
- **Commits.** Ledger 921d3b78b; for example C01 589aee5e3, C02 5c1226237, C03 d839b069d, C04 00b421796, C05
  8efaea013. Second-round red teams on C01-R3/R4, C03-R3 and C16-R2. Records moved to
  `docs/lab/paper/evidence/literature/redteam-C*.json` at 9b6750ccc.
- **Verdicts.** Claims: 18 narrow, 1 concede (C04: every matched comparison favours one agent or ties), 1 stands
  (C10, as narrowed design rationale). Reasons: 45 narrow, 25 concede, 8 stand, 2 drop (C01-R3 and C01-R4, then
  rewritten under the four-reasons rule).
- **Answers (red-team register at 7e01158d3).** 541 contrary entries over claims, reasons and displaced reasons (377
  named in a review file). 1,257 red-team answer items: a (rebuttal with verified evidence) 52, b (narrower wording)
  435, c (concession) 749, d (drop or replace) 28; 8 items carry two types. 234 review-response items (a 1, b 50,
  c 179, d 4). 130 claim-level items (a 3, b 58, c 68, d 2). 0 findings without an answer type. 2,317 wording_log
  entries.
- **Headline.** Concession and narrower wording, not rebuttal, answer most findings.
- **Working file.** `docs/lab/paper/redteam-register.md` (7e01158d3); its counts move here and its dispositions to
  `assertionoutline.md`.

### 5.2 Earlier waves

| Review | Date, commit | Findings by severity | Dispositions | Headline | Working file |
|---|---|---|---|---|---|
| Adversarial PC review (RP-034 draft) | 2026-12-03, bcdcb8f06 | 8 must-fix (M1-M8), 14 should-fix (S1-S14) | Answered in the revision at aee01525; node checks recorded in its Round 2 section | Weak reject: no experiment tested the titled LLM contribution; four headline readings contradicted by the raw data | `docs/lab/paper/adversarial-review.md` (bcdcb8f06) |
| Citation review and final audit (RP-035/036) | 2026-12-03, 196352301 | Not graded | Applied to the manuscript at the time; counts not re-run after the node alignment (its own note) | Manuscript citations checked after the adversarial revision | `docs/lab/paper/final-audit.md` (196352301) |
| Manuscript-node audit (RP-002 T026) | 2026-12-03, 438f4d6ff | 52 locations: 16 ok, 20 narrowed, 16 concessions added | Fixed in the same commit | No sentence exceeds its argument node | `docs/lab/paper/manuscript-node-audit.md` (438f4d6ff) |
| Full re-read audit (RP-176) | 2026-12-04, 09c1e468e | 373 links: 207 ok, 158 minor, 8 major, 0 hash failures | 196 fixes applied, 1 adapted, 33 declined (manuscript-field defects passed to the lead, or false matches) | Every counted link re-read from its cached file | `docs/lab/paper/archive/reread-audit/` (9b6750ccc) |
| First referee wave (RP-179) | 2026-12-04, 1b33613dc | 63 objections: 29 major, 34 minor | All 63 answered: a 5, b 33, c 20, a+b 3, already answered 2 | Six simulated referees (MIR, agents, HCI, stats, systems, ethics); grades went from 4 A / 11 B / 5 C to 3 A / 12 B / 5 C | `docs/lab/paper/archive/review-wave1/` (9b6750ccc) |
| Second referee wave and fact audit (RP-180) | 2026-12-05, 342dbfc26 | 49 objections: 20 major, 29 minor | All 49 decided: a 2, b 32, c 14, a+b 1 | Five more fields (cc, DAW, law, PL, RSE); X8 failures classified; grades went to 0 A / 15 B / 5 C | `docs/lab/paper/archive/review-wave2/` (9b6750ccc) |

## 6. Open items

**Update 2026-12-12:** this table shows the state before the runs ended. For the closeout, the current states are in the
section "State at sign-off" of the checklist linked below. Items 14 to 18 still belong to the 400 USD study.

What still blocks the X06 closeout or the 400 USD study, at 9515a2225. XR ids are the rows of
[x06-research-closeout-checklist.md](../research-review-audit/x06-research-closeout-checklist.md) (d4fd298fd).
Limitations that block nothing (for example REV-04's six raw-only numbers) are not listed.

| # | Item | Source | Blocks | Waits on | Owner |
|---|---|---|---|---|---|
| 1 | Fill all 42 entries with outcome, effective n, shrink counts and not_run reasons; run inventory with every attempt | REV-11; XR-12, XR-17 | X06 | Runs end, verified result files | Research |
| 2 | Check the REV-06 reframe at closeout and fill RC1 slots A-J | REV-06; XR-07, XR-22 | X06 | Item 1 | Research |
| 3 | Candidate-study register with RC1 cost per cell | REV-14; XR-21 | X06 | RP-031 report (XR-16) | Research |
| 4 | REV-17 rerun on the filled manuscript (the 113 vs 115 count settled at 113 and the offline DOI settled, a769c746b, 2026-12-09) | REV-17; XR-23 | X06 | Item 2 | Research |
| 5 | Same-host Track A label: a dated, owner-approved deviation row before any reproduction output | REV-13; XR-03 | X06 (Track A) | Owner via PM | Owner, research drafts |
| 6 | Tracks A1 and B2 after the window | REV-13; XR-18, XR-19 | X06 | Item 5, custody copy | Engineering runs, research compares |
| 7 | Track C1 record gaps: MG-963 ledger cites run 185826Z, not the gate on 3190b5597 | REV-13; 32c168faf | X06 record | PM | PM |
| 8 | Owner acceptance of the narrowed literature-audit scope (counted and contrary links, not all 807 PDFs) | REV-18 item 5; XR-25 | X06 | Owner via PM | PM |
| 9 | Seven doc-cut decisions | REV-16; XR-04; packet 73b2cdc54 | X06 and the merges into this file | Owner via PM | Owner, research drafts |
| 10 | RP-031 report pins and the two open analysis rules (MG-923 "met" fields, variance-block statistic) | XR-01, XR-02 | X06 (RP-031 report) | None for XR-01; before step 9 for XR-02 | Research |
| 11 | Packaging fixes: path clean-up, W3C line for `xml.xsd`, optional Qt note | REV-15; XR-24 | Any paper package | None | Research |
| 12 | The two links with no review | REV-09 (REV-02 acceptance) | Neither; disclose if untraced at X06 | None | Research |
| 13 | Empty `neto2026.pdf` in MG-doc | REV-01 | Neither | Owner | PM to the owner |
| 14 | Independent oracles and controls: MG-1102 (S-2, S-7), MG-1103 (S-10); placements in MG-1037, 1044, 1045, 1047, 1049, 1050 | REV-10 | 400 USD study (before any outcome is scored) | Feature backlog: MG-1102, MG-1103 | Engineering |
| 15 | S-9 and S-11 protocol clauses (fidelity pass rules; oracle-product acceptance rule) | REV-10 | 400 USD study protocol | Item 14 designs | Research |
| 16 | Metric validity study with an independent oracle (CS-8); REV-12's 8 gaps | REV-12, REV-14 | 400 USD study endpoints | Item 14 | Research and engineering |
| 17 | Owner's 11 questions; budget choice (raise CS-1 n or fund one second study); P08 reviewer approval | REV-14 | 400 USD study registration | Owner, reviewer | Owner via PM |
| 18 | Independent-host reproduction and a byte-reproducible build (F27 notes, no MG id) | REV-13 | 400 USD study reproduction claims | Feature backlog (current engineering work) | Engineering |
| 19 | Licence items 1-4, 7, 8 (missing licence fields, MIDI Association documents, provider terms per key) | REV-15 | 400 USD study artifact release | None | Research; provider terms PM |
| 20 | Disposition of the 56 sweep works, first the partial contradiction of C05 | Literature sweep | Neither for X06; study design input | Research-lead read | Research |
| 21 | Read RP-001 (source S085) and confirm the SMF analysis of REV-17 leftover fixes, section 1 | REV-17 (`rev17-leftover-fixes.md`) | Neither; carried (RP-189, 2026-12-12) | Owner adds the PDF | Research |
| 22 | Placement of inputs outside the split map (`novelty-matrix.md`, `baseline.md`, `exp/x8-results.md`, `v2/*` and others) | REV-16 (`technical-report-assembly.md`, choice 12) | Closed 2026-12-12 (RP-189): each file has a disposition in `docs/lab/idea-inventory/lab-dispositions.tsv` | None | Research |

Added by the 2026-12-09 merge: items 21 and 22. Limits that block nothing are kept in their sections, not here:
the MG-769 gate logs and counts rest on the ledger (4.3); the three borderline directness calls (4.2); the two names
"400 USD study" and "$400 study" (REV-17).

## Merged from docs/lab/clean.md (RP-223 wave 2, 2026-12-10)

This section holds the full text of `docs/lab/clean.md` as it stood before RP-223 wave 2; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### MidiGenesis Lab — public-facing documentation cleanup proposal

**Date:** 2026-12-07 (US Eastern)  
**Status:** proposal for owner, research lead, engineering lead and project manager; no file movement, deletion, branch rewrite or activation authorized.  
**Inventory pin:** [c3ae86fcd77edf3b217a4a82e354c2ad7462ca0a](https://github.com/Coastrnaut/MidiGenesis/tree/c3ae86fcd77edf3b217a4a82e354c2ad7462ca0a/docs/lab).  
**Companion:** [research-review.md](../research-review.md).

#### 1. Goal and governing principle

Make the public repository immediately intelligible to a visitor, researcher, external referee or contributor without destroying the detailed engineering and research record. The lab is valuable precisely because its negative results, preregistration history, failed experiments, source audit and tooling are preserved. The problem is navigation, redundant views, and competing entry points, not the mere existence of evidence. The public face should have a small number of curated entry points, while machine-readable data, archived plans and full review histories remain discoverable by direct paths.

Do not tidy away inconvenient findings. Do not move active paths, regenerate a frozen registration, delete audit data, conceal AI-assisted review, or change evidence hashes for appearance. Respect the latest owner-approved Round 7 engineering-before-freeze sequence, role boundaries, C++/CMake tooling consolidation, protected holdout rules and existing engineering ledgers. This plan does not add a release gate or postpone MG-769. The proposed physical reorganization is deferred until a safe post-evidence window and separate authorization. Additive indexes can be considered earlier by the lead if they do not conflict with a running gate.

#### 2. What is actually in the lab

Recursive Git tree at the pinned commit, 2,654 tracked files and 48,761,186 bytes (48.76 decimal MB; not compressed Git storage). Some files are binary samples. These counts describe the pinned tree, not a complete reference/caller audit or judgment of necessity.

| Area | Files | Approx. MB | Purpose and disposition |
|---|---:|---:|---|
| paper/ | 548 | 26.39 | Research publication, source/evidence registers, histories, scripts; curate front door, preserve canonical inputs |
| engineering/ | 1,776 | 13.79 | Active AutoCreator, per-round evidence, historical plans, research and other engineering records; keep authoritative paths |
| round6/ | 56 | 3.52 | Frozen study design, prompts, migration map, tools and fixtures; protected from cleanup |
| eng-support/ | 45 | 1.74 | Research-to-engineering handoff, verification and audits; distinguish active findings vs historical |
| reference/ | 67 | 1.43 | User/developer and generated interface references, some pointing to external docs; index and remove duplicate ownership only after caller audit |
| mg621-sentence/ | 5 | 0.32 | Measured research case and data; preserve |
| process/ | 7 | 0.31 | Existing cleanup and C++ migration maps; reuse rather than invent parallel processes |
| cycles/ | 32 | 0.21 | Generator discovery inputs/results/reviews; tested, preserve |
| songs/ | 19 | 0.21 | Original MGL/MIDI fixtures and tools; provenance and test inputs |
| ep-pilot/ | 11 | 0.16 | Pilot compositions, fixtures, report |
| songs2/ | 20 | 0.14 | Further compositions, fixtures and scripts |
| agents/ | 8 | 0.09 | Current role prompts, steering, readiness; internal process, not a new public claim |
| research-review.md | 1 | 0.09 | Independent advisory review; maintain a clear status label |
| round7/ | 5 | 0.03 | Next-round study/migration planning; current direction, not completed evidence |
| Remaining folders/root files | 54 | 0.34 | Cookbook, design, owner workflow, examples, plans and other documents; inventory individually before moving |

The first three directory families account for about 89.6% of bytes. Paper and engineering alone account for 2,324 files (87.6%). Focus first on navigation to these areas. Do not assume the 1,134 small engineering/research files or 355 paper/lit files are useless because they are numerous; they contain machine-readable history or source-level evidence.

##### 2.1 Paper substructure

| Existing area | Files | Approx. MB | Reader-facing treatment |
|---|---:|---:|---|
| lit/ | 355 | 15.02 | Internal working research and historical reviews, retained for audit; link via one evidence index |
| review2/ | 31 | 1.89 | Second simulated referee wave and fact checks; link through review history |
| audit/ | 44 | 1.48 | Reread and verification records, manifest and per-claim dossiers; keep exact paths |
| peer-review/ | 25 | 0.51 | Simulated review record and grade history; label correctly |
| argument-nodes/ | 20 | 0.06 | Claim-specific warrants, qualifiers, experiments; expose via claim index |
| exp/ | 18 | 0.24 | Historical experiment programs/results; retain for reruns |
| v2/ | 16 | 0.34 | Frozen decision rules, worksheets, results placeholders, migration rules; active and protected |
| tools/ | 7 | 0.14 | Source retrieval, integration, citation health and audit tools; preserve for reproducibility |
| Root of paper/ | 32 | about 6.72 | Manuscript, registers, outline, history and indexes; curate navigation |

Large root documents include sources.json (1,748,483 bytes), evidence-register.json (1,287,214), assertionoutline.md (521,437), search-log.jsonl (517,311), counterarguments.md (414,144), sources.csv (357,980), SOURCES.md (283,720), manuscript.md (249,246). These are not equivalent duplicates: JSON, CSV, bibliography and human-readable views may have different consumers and semantics. Determine their actual generators, hashes and callers before deciding which views can become generated-on-demand. Do not delete the primary source register or assertion outline.

#### 3. Public-facing information architecture

##### 3.1 Lab root: one compelling landing page, not a relocation

The current docs/lab/README.md is a substantive generator-discovery-lab guide (MG-255), including commands and CTest behavior. Preserve it; the README is not empty or obsolete. A future additive opening navigation section can retain the original material verbatim and point to the current discovery-lab section. Do not silently rewrite that document into a generic index and lose the MG-255 protocol. Proposed landing navigation:

| Visitor question | Canonical destination |
|---|---|
| What is MidiGenesis research trying to establish? | paper/README.md (proposed reader guide), manuscript.md |
| What is proven, and what remains untested? | manuscript results/limitations, paper claim index, research-review.md |
| How do I reproduce the computational evidence? | paper artifact manifest and reproduction guide, round6 registration/evidence record when released |
| What experiments and evaluations have been done? | discovery lab, cycles, paper/experiments.md, round6, engineering round records |
| How does the software work? | reference/README.md, design/orchestration, canonical docs outside lab |
| How is development organized? | engineering index, agents/README.md, process/ |
| Where are the example songs and guides? | engine-cookbook, songwriter-guide, songs/songs2/ep-pilot |
| Where is the private PDF library? | Paper source-access note with citation URLs; no public archive content or credentials |

Keep README short at the top (roughly one screen of navigation) with current paper status, no-human-study scope and clear separation of research evidence from feature plans. Put any fuller existing technical guide below, or only relocate through the dependency procedure in section 7. Mark clean.md as proposed maintenance, not a public research finding.

##### 3.2 Paper front door (proposed paper/README.md)

A visitor should see a small set of six logical entry points, even though underlying files stay intact:

1. **Read the paper:** manuscript.md, with precise status (preprint/draft, evidence-build SHA, no claim of acceptance or external peer review).
2. **Understand the argument:** assertionoutline.md, argument-map.md, compact generated C01–C20 index pointing to individual argument nodes. No need to open 80 individual reasons to understand the headline thesis.
3. **Inspect results:** experiments.md, preregistration.json, deviations.md, artifact-manifest.json and linked final evidence release. Distinguish recorded replay, controlled mechanisms, descriptive checks, exploratory provider observations and open comparisons.
4. **Find scholarly sources:** a concise source access/verification guide linking SOURCES.md, bibliography.bib, source/evidence register and matrix. Public DOI/arXiv/official links; private MG-doc remains private. No copied full-text corpus.
5. **Reproduce:** one current recipe with pinned environment, documented commands, expected artifact identities, lawful inputs and known limitations. Historical reproduction recipes stay linked as dated history. Link the actual existing reproduction plans/rules without suggesting unrun tracks passed.
6. **Review and limitations:** research-review.md, final-audit, review2/ and peer-review/ through one review-history index. The project reviews are simulated AI-assisted review passes, not independent human peer review. Preserve unanswered/reframed objections, negative results and grades as recorded.

Show three status categories at a glance: observed, design rationale, proposed/deferred. Avoid a dashboard with dozens of redundant grade metrics. The frozen rubric is a research tool, not a public certification label. A completed feature ledger does not establish scientific validity.

##### 3.3 Proposed logical tree, with current paths retained

The following is navigation, not instructions to move folders. A future physical organization can be evaluated after the evidence is finalized.

```text
docs/lab/
  README.md                         # curated navigation + existing discovery guide
  research-review.md                # external-style advisory assessment; actual status
  clean.md                          # maintenance proposal
  paper/
    README.md                       # new reader guide
    manuscript.md                  # canonical paper
    assertionoutline.md             # canonical full argument
    argument-map.md / argument-nodes/
    experiments.md / preregistration.json / deviations.md
    bibliography.bib / SOURCES.md / sources.json
    evidence-register.json / claim-evidence-matrix.csv
    artifact-manifest.json
    exp/ / tools/ / audit/           # executable and verification evidence
    lit/ / review2/ / peer-review/  # evidence history, indexed not duplicated
    v2/                            # active rules and outputs, immutable inputs
  round6/                           # active registered protocol and transition
  round7/                           # engineering/research proposals and migration
  engineering/                      # engineering source of truth + archive
  eng-support/                      # verified research-to-engineering handoffs
  reference/                        # canonical references index
  agents/                           # internal collaboration prompts/steering
  process/                          # process and cleanup history
  cycles/ / promoted.json           # tested discovery data
  design/ / catalog/                # architecture and catalog records
  cookbook/ / params/ / p1/ / songs/ / songs2/ / ep-pilot/
  mg621-sentence/ / prompt-kit/ / owner/
  pdf/.gitignore                    # local private cache guard, never public PDFs
```

The existing lab README and reference README contain working links, and lab fixtures are referenced by scripts, CTests and paper manifests. Navigation improvements should be compatible with their current positions. In particular, never move the frozen experiment registration, fixture paths, source hash files or v2 rules because a diagram suggests a cleaner hierarchy.

#### 4. Paper cleanup recommendations by file type

##### 4.1 Preserve canonical records

- manuscript.md: one authoritative current draft, pinned per published evidence version. Prepare a venue-specific concise paper only as a reproducibly derived export or explicitly distinguished manuscript, not a competing source of truth.
- assertionoutline.md: generated full outline from the research integration tool; keep all twenty claims and eighty reasons. Introduce a compact index generated from the same data rather than a manually maintained alternate outline.
- argument-map.md and argument-nodes/: keep role of warrant/qualifier distinct from the generated evidence list. No repeated source paragraphs in overview.
- evidence-register.json and sources.json: retain independently versioned schemas and semantics. If they overlap, document which is authoritative for each field. Do not merge schemas casually; downstream tools may require separate registers.
- bibliography.bib, claim-evidence-matrix.csv, SOURCES.md and sources.csv: document generator commands, pinned inputs, expected outputs, and whether each is tracked canonical, required reproducible derived artifact, or optional generated view. Prefer one concise human-readable source index with stable anchors.
- preregistration.json, artifact-manifest.json, deviations.md, experiments.md, v2/decision-rules.md, v2/deviation-log.md and associated freeze records: immutable where registered. Retain all exact versions needed to verify past work.
- review history, source-level audit, counterarguments, redteam-register: preserve whether accepted, narrowed, contrary, unreviewed or unresolved. A single review-history README can guide readers without hiding earlier objections.

##### 4.2 Candidate archival and generated-view work (after approval)

Investigate lit/candidates/scout-* and intermediate review-round files, obsolete duplicate reports, historical worksheets, old citation-health snapshots and search exports. They are candidates for a navigational archive, not deletion. The existing integrate.py, reread_audit.py, citation_health.py, build_sources.py and other tools may glob these paths. Some old reviews determine current counts by load order, not merely by content. Do not remove older reviews before proving the same integration result and preserving the audit trail.

Possible approach: add a versioned inventory of all records with role, owner, input/output status, scope, source SHA, dependencies, retention and visibility. Use file tags or a generated index to classify active/historical/generated/private-local without physical relocation. When a report is immutable historical evidence, link its commit and original path from the archive index. Only after a later approved change can identical redundant artifacts move to an archive path or become reproducible on demand.

Do not use history rewrite, force-push, submodule conversion, Git LFS conversion or replacement of historic commit identities as a cosmetic cleanup. Do not move a file to a private repo merely to hide contradictory findings. Moving sensitive or copyrighted material out of a currently public repository does not erase historic disclosure; if a real disclosure is found, report it and handle it through a separate authorized remediation plan.

##### 4.3 Reduce manuscript overcrowding

The current manuscript has a long technical body and extensive appendices. A reader guide should surface the six fixed narrative claims and the bounded experimental contribution. A venue-specific main paper can be more concise with a separate technical supplement (methods, all 20 claims, negative results, source traceability). Preserve the authoritative original and the complete record. Do not rewrite the abstract or remove qualifications just to make the paper shorter. Include a clear “not tested” table (matched live-agent comparison, human listening, general superiority, external reproduction until observed). Preserve the existing no-human-study scope and AI assistance disclosure as required by venue policies; do not confuse repository Git attribution conventions with scholarly disclosure.

##### 4.4 Evidence review visibility

Keep the critical research-review.md at lab root as requested, linked from paper/README.md. Label it advisory with the actual full-text audit coverage, not as a published peer review. The ongoing review should maintain a compact summary with dated appendices, source coverage and status. Never overwrite unresolved issues or append duplicated one-shots indefinitely. Keep one current research-session one-shot at the end, with dated historical prompts accessible if needed.

#### 5. Whole-lab cleanup

##### 5.1 Engineering (1,776 files)

Engineering/rounds holds active, historical and generated records; engineering/research has 1,134 files. Preserve the active engineering/autocreator.md path, exact ledger/report relationships and existing engineering/rounds/archive plans. Add a current-vs-historical index identifying the active round and actual verified status from the ledger, not a manually edited competing dashboard. The three largest historic AutoCreator plans are not expendable just because they are large. Existing CLAUDE.md calls them by path. Engineering owns report regeneration, ledger integrity and its own cleanup gates. A generated engineering summary could replace repetitive *navigation*, not the ledger or evidence.

##### 5.2 Round 6 and Round 7

Round6/prompts.md is large (1.29 MB) because it contains generated feature prompts; its generation tools, hashes, frozen entry text, ledger proposals, power rechecks and path map are scientific/governance dependencies. Keep them unchanged for the current evidence window. If improved navigation is needed, create a small round index with links/entry IDs, not a different prompt set. Round7 contains current study and migration plans; preserve dates and owner amendments. Do not treat them as already completed research. Separate future comparative study proposals from current pre-freeze engineering scope.

##### 5.3 Eng-support and design

eng-support contains red-team verification, bug audit, theory definitions and tools, and large derived JSON/data files. Classify each item as open finding, verification artifact, resolved historical issue or generated analysis. Link active handoff and exact disposition; retain the underlying record. Design/orchestration and catalog files may describe product behavior; compare against canonical reference docs and code before proposing consolidation. A reference document should have a single owner and a date/source SHA where generated.

##### 5.4 Reference and product-facing documentation

reference/README.md already directs readers to docs/guides, docs/mgl, docs/samples and other canonical locations. Check for duplicate guides and stale links; avoid creating a second canonical public product manual in lab. For each duplicated reference record: identify actual generator/owner, content equality vs drift, external links and CTest dependencies. Prefer short pointers or generated views only after compatibility checks. Preserve CLI/MCP/schema documentation required by automated checks. Avoid moving files back out of lab against the owner direction to keep non-product/non-build work there.

##### 5.5 Historical experiments and examples

cycles/, promoted.json, cookbook/, params/, p1/, mg621-sentence/, songs/, songs2/ and ep-pilot/ contain experimental material and exact fixtures. The current lab README says lab_tool check . reruns each committed brief, compares report JSON/Markdown byte-for-byte and regenerates promoted presets. The paper's preregistration explicitly names song/EP fixture globs. Keep their paths and binary artifacts, including failed cycles, unless an authorized post-freeze migration reproduces both old and new behavior and preserves old run references. A single examples/experiment index could group their reader-facing presentation now without changing physical paths.

##### 5.6 Agents, process, owner and prompt kit

agents/ contains operational resume prompts, steering and readiness; process/ already contains cleanup inventories, scripts consolidation and C++ renames. Add navigation that distinguishes public scientific record from working agent instructions. Reuse process/cleanup-2026-12 and scripts-consolidation-plan.md rather than inventing competing cleanup tracks. Keep owner-facing validation/listening-loop historical documents clearly separate from the computational-only paper; no new human study or claims of human approval. Prompt-kit should indicate whether a document is exploratory, shipped or historical. Do not treat a prompt as evidence of efficacy.

##### 5.7 PDFs, privacy, licenses

docs/lab/pdf contains a .gitignore, not the source archive. MG-doc is private and includes copyrighted material; do not mirror it into public MidiGenesis, upload extracted full texts, or include credentials/private paths in public-facing docs. Public research artifacts should use concise attributed findings, canonical citation identifiers and lawful open-source/derived data; unknown license does not grant redistribution. Review generated files and histories for secrets, provider responses, personal information and proprietary/copyrighted material before publication. Keep the local protected holdout and backup completely untouched: no listing, hashing, copying, deleting, or moving. Do not place them in a public or private archival migration.

#### 6. Classification and source-of-truth policy

Introduce a lightweight inventory (for example Markdown table or CSV generated from the Git tree, chosen by lead) with the following fields: path, role/owner, document class, canonical inputs, generator, consumers, status, retention, visibility, and protected hash or original commit. The manifest itself is documentation, not another authoritative feature ledger. Use existing inventories where possible.

| Class | Default handling |
|---|---|
| Active normative | Keep path, owner and required schema; no deletion |
| Frozen scientific input | Preserve exact bytes, hash, path and historical commit; no cosmetic edits |
| Run/evidence output | Preserve original; derived presentation may be added separately |
| Generated view | Document producer and reproduction command; retain while referenced |
| Historical decision/review | Keep dated snapshot and provenance; index, do not erase |
| Public explanatory | Concise, canonical link, status and scope; avoid redundant copies |
| Private-local/restricted | Ignore and protect; no public redistribution |
| Candidate redundant | Require exact comparison, caller proof, owner decision and rollback before removal |

Recommended documentation conventions: start with purpose, owner, status, source/commit if applicable, and next navigation link; use stable anchors and relative paths; distinguish tested, observed, design, planned, and unknown. Every date-sensitive status should be derived from its source or labeled as of a specific commit. Avoid requiring every historical Markdown file to be rewritten to comply with this convention.

#### 7. Safe migration procedure (only after approval)

##### Phase 0 — Inventory and dependency graph

Pin main/research heads; record exact file paths, Git blob SHAs and byte counts. Resolve the authoritative owners. Use repository-wide fixed-string search for each candidate path and basename, including CLAUDE.md, .specify, specs, CMake, CTest, scripts, src/include, Python/C++ tools, generated JSON/CSV, CI, docs and links. Search dynamic path construction, directory globs, manifest hashes and schema readers; direct grep alone misses dynamic dependencies. Do not search or inspect protected holdout directories. Inspect existing cleanup inventory and current engineering migration map. Include external citations and published commit links where known. Mark unknown consumers as blockers to moving, not proof of absence.

##### Phase 1 — Additive reader navigation

Propose only short reader guides, navigation links and status summaries: paper/README.md, a top section in lab/README.md preserving MG-255 content, and perhaps an engineering index if the actual existing index does not already serve. Avoid extra manual dashboards. Use scoped documentation-only commits, lead-approved timing, and validate links/anchors. No changes to current canonical paths, scripts, frozen content, results or ledger. If active work risks overlap, defer without blocking research.

##### Phase 2 — Compare and rationalize generated views

For each generated document identify generator and input SHA, reproduce in an isolated scratch checkout, compare exact expected content, and identify every consumer. Propose retaining one canonical input and documented output policy. Verify that source integration reproduces all current counted/contrary links and 20 claims/80 reasons before/after any later approved restructuring. Preserve historical inputs and hashes. Do not modify the active integration code solely for tidiness.

##### Phase 3 — Optional physical archive migration

Only after the evidence window closes or owner explicitly authorizes a scientifically safe alternative, propose per-path old -> new mapping, stable legacy links or redirect stubs where safe, test plan and rollback. Use small ordinary Git commits on an isolated branch; do not rewrite history. Preserve exact content hashes for evidence. Update references only for approved moves; keep archived historical references to original immutable commits. If any frozen input path changes, consult the existing governance and reproduction requirements; prefer retaining it indefinitely. No path changes for a registered experiment in progress.

##### Phase 4 — Verify before merge

Engineering lead owns build/test/governance gates and merge. Use the current supported CMake/CTest and repository tools (do not resurrect retired scripts or invent new build tools); check actual documented target names/presets. Research lead independently verifies source registry, counts, argument integration, manuscript references, artifact manifest and all freeze/equivalence checks using allowed inputs. Test GitHub-relative links and anchors, schema loading, dynamic glob resolution, documented CLI examples and generated-file reproducibility. Compare evidence identities against the baseline; no new treatment or holdout runs merely for cleanup. PM confirms owner-approved scope, role ownership, path map, no hidden blocker and safe merge window. Use non-force fast-forward/normal merge as appropriate. Roll back via an ordinary revert if regression occurs; no destruction of historical evidence.

#### 8. Prioritized proposed work register

This is a proposed cleanup backlog, not an engineering/research ledger or activation of new feature IDs.

| ID | Priority | Proposed work | Acceptance |
|---|---|---|---|
| CLEAN-01 | First | Add concise paper reader guide | All six paths resolve; draft and review status accurate; no frozen edits |
| CLEAN-02 | First | Add lab landing navigation preserving MG-255 | Existing guide, commands and discovery results retained; one front door |
| CLEAN-03 | First | Source/evidence ownership and visibility map | Canonical input/output fields and private restrictions explicit |
| CLEAN-04 | First | Review-history index and negative-result discoverability | All prior waves, unresolved findings and limitations reachable |
| CLEAN-05 | First | Engineering and round navigation | Active plans clearly distinguished from archives; no manual competing ledger |
| CLEAN-06 | High | Paper path/dependency audit | Actual glob/caller references and protected hashes, no guesswork |
| CLEAN-07 | High | Lab-wide path/dependency inventory | All areas classified, current code migration and existing cleanup maps reconciled |
| CLEAN-08 | High | Generated-source/view duplication review | Before/after equivalence proven in scratch; no deletion without approval |
| CLEAN-09 | High | Public artifact license/privacy review | No restricted source PDFs, tokens, private transcripts or holdout; lawful derived records |
| CLEAN-10 | Later | Concise publication manuscript + supplement proposal | Full argument and all limitations preserved, venue suitability documented |
| CLEAN-11 | Later | Historical records index / optional archive moves | Original commit/path/hashes and callers preserved, authorized post-freeze |
| CLEAN-12 | Later | Regression/governance/link checks | Current tests, stable refs, identical evidence semantics and rollback verified |

#### 9. Suggested measurable success criteria

These are navigation and maintenance goals, not new paper or freeze requirements.

- A first-time visitor can locate the paper, limitations, evidence, source bibliography, reproduction recipe and review history directly from one reader guide.
- The paper root has a small number of *presented* reader-facing links; underlying files and registered paths need not be reduced.
- Every active normative/frozen document and generated view has an identified owner and source-of-truth policy.
- Zero accidental modification of frozen hashes, original negative results, source-level verdict history or experiment paths.
- Zero unapproved private PDF, raw transcript, credentials or protected holdout exposure.
- All new navigation links valid; no competing manual status ledger.
- A reproducible path map and tested rollback exist for any later physical move; if a dependency is uncertain, retain the file in place.

File count alone is a poor goal. A 548-file research record that is navigable and independently verifiable is preferable to a superficially clean ten-file paper with missing provenance. Do not promise a particular deletion count or size reduction before dependency audit.

#### 10. Role coordination and scope

Research lead owns paper navigation, literature metadata, review status and source provenance. Engineering lead owns actual C++/CMake tooling, build/test consumers, active ledger and safe merge windows. PM reconciles owner decisions and prioritizes non-disruptive work. No one should treat this document as approval to merge or alter another role's active work. The current evidence-build migration and registered runs take priority over cosmetic cleanup.

The current change adds this proposal and updates the requested critical review only. It does not change the lab README, paper files, frozen registrations, source code, active ledgers, or any existing artifact path. No full path-level dependency scan or build/test execution has been performed for this proposal. The counts are verified from the Git tree; suggested classifications are provisional judgments requiring role-owner review. This is deliberately the safest first step.

#### 11. Optional one-shot for the current research session — planning only

```text
Read docs/lab/clean.md and docs/lab/research-review.md from origin/main. The owner requests recommendations for a clean, public-facing lab and paper folder without overcrowding. Continue the existing research session; do not restart, pause engineering, move/delete files, edit frozen protocols or open the protected holdout. Treat clean.md as an advisory proposal, not authorization to execute a cleanup round.

Reconcile live paths with the existing process/cleanup-2026-12, scripts-consolidation-plan, C++ migration map and owner-approved Round 7 engineering-before-freeze plan. Prepare a dependency-aware, minimal public navigation proposal: concise paper README, lab landing section that preserves the MG-255 discovery-lab guide, links to canonical paper, assertion outline, experiments, evidence/source register, artifact reproduction and review history. Clearly label simulated agent reviews, drafts, design hypotheses and measured results. Keep all contrary evidence and current research-review findings visible. Private MG-doc remains private; no copied PDFs or extracted full text in public artifacts.

Propose source-of-truth and retention classifications for every paper/lab area and a path/caller inventory before any physical archive move. Use existing tooling and role boundaries; no new MG/RP IDs, ledger writes, migrations or builds without authorization. No cleanup should disrupt evidence freeze, active gates or ongoing literature audit. Send PM/engineering a concise proposal with current SHAs, protected paths, link validation and safe timing. Keep any implementation proposal separate from the independently verified source audit. Ask the owner only for actual decisions needed to execute later changes; do not re-ask existing decisions.
```

#### 12. Execution record (research lead, 2026-12-07, baseline main 453d19d2e)

Done, as additive changes only (no file moved, deleted or rewritten; no frozen file touched):

- **CLEAN-01** reader guide: [paper/README.md](README.md). It has six entry points, current status, the measured, design, planned and not-tested split, the review history and the authoritative-versus-derived table, checked against the docstrings of `tools/integrate.py` and `tools/build_sources.py`.
- **CLEAN-02** lab landing: a navigation section added at the top of [README.md](../README.md). The MG-255 discovery-lab guide below it is unchanged, byte for byte.
- **CLEAN-03 and CLEAN-04**: covered by the paper guide's authoritative-versus-derived table and its review-history table. Every review wave stays reachable as written.
- **CLEAN-06 and CLEAN-07** inventory: [process/cleanup-2026-12/lab-inventory.csv](../process/cleanup-2026-12/lab-inventory.csv). It holds all 2,655 tracked files with bytes, git blob, last commit, class, owner, the count of code and document files that name each path, examples and identical copies. The counts come from a token index of every tracked text file. Paths built at run time (directory globs, load order) are not seen, so a count of 0 means "not named", not "unused".
- **CLEAN-09** quick public-artifact check: no tracked PDF under docs/lab, and no API key, access token or private-key pattern found by a pattern search. This is not a full licence review.

Findings that change the plan:

- **No duplicated documents.** The only byte-identical files are 22 groups of small per-feature stubs in `engineering/research/register/feature-map/` (one record per MG id, identical because the content is generic) and three empty search results in `paper/lit/candidates/scout-contra/`. The empty results are a negative-result record. Neither group is redundant.
- **1,255 files are named nowhere, but they are not unused.** 1,140 are engineering per-feature records; the rest are discovery cycles (read by `lab_tool check`), song MIDI fixtures, `paper/lit/candidates/` searches and the two simulated review waves, which the paper tools load by directory and in load order. Removing them would change counts or break checks.

Deferred, with the reason and the earliest safe time:

| Item | Reason | Earliest |
|---|---|---|
| Physical archive of `paper/lit/`, `review2/`, `peer-review/`, `audit/` | `integrate.py`, `build_sources.py` and `reread_audit.py` load these folders by glob and in load order; counts would change; the paper is pinned | after the Round 6 evidence pack and Paper v2, with a before/after integration diff (CLEAN-08, CLEAN-11) |
| Any change under `round6/` | frozen registration and generator; entry hashes | never for the frozen files; navigation only |
| `paper/v2/` reorganisation | pre-run notes and rules are fixed before results | after Paper v2 |
| `engineering/` (1,776 files) | engineering-owned; ledger, report and gate dependencies; Round 7 work is active | proposal sent to engineering for a window after the freeze |
| Generated views (`sources.csv`, `SOURCES.md`, `assertionoutline.md`, the matrix) made generated-on-demand | named by documents and checks; reproduction must be shown first | after Paper v2 |
| Loose root files (`engineering-plan.md`, `mcp-trial.md`, `production-strategy.md`, `ai-songwriting-agenda.md`, `literature-llm-composition.md`, `pipeline-map.md`) grouped into a folder | each is named by 6 to 66 other files | post-freeze move with a path map, if the owner wants it |
| Concise venue manuscript and supplement (CLEAN-10) | Paper v2 results not yet in | after Paper v2 |
| Full licence and privacy review of derived records (CLEAN-09) | needs per-source licence data | with the next source-register update |

##### 12.1 Before the freeze (owner decision relayed by the PM, 2026-12-07: "have research and engineering do their cleanups before the freeze")

- **Archive moves replaced by archiving in place (lead decision, reversible).** Measured with `git grep` at 1a080fa16:
  - `paper/lit/` is named by 360 gated `specs/` files, by `.autonomy`, by frozen `round6/` documents and by engineering C++ that reads it at run time (`tools/repo_check/checks/style_band_sources.cpp`, which loads `lit/C13.json`, `C15.json` and `C16.json`). It is also the authoritative record folder, not an archive.
  - `review2/` and `peer-review/` are cited by the pinned `manuscript.md` and by 1 and 6 gated specs.
  - `audit/` is cited by 14 gated specs.
  - Each loose root note is cited by 1-43 gated or frozen files.

  Moving any of them would leave references in records that may not be edited. So each folder now has a status README (historical, what superseded it, why it stays), and `README.md` has a status table for the root notes. No file was moved (43eada558).
- **Generated views (CLEAN-08): they reproduce.** `tools/integrate.py` and `tools/build_sources.py --offline` were rerun on a scratch copy of `docs/lab/paper` at 43eada558. All 13 derived files match the committed ones except for three expected differences:
  - line endings: the tools write CRLF on Windows, and git stores LF;
  - the `generated` date in `sources.json`;
  - the cache-folder path in the source views, which came from the scratch location.

  `build_sources.py` reported 0 network requests. The views stay tracked, because documents and checks name them, and they can be rebuilt from the records at any time.
- **Licence and privacy (CLEAN-09): no fixes needed.** Scan at 45e8b3f1d over `paper/lit`, `audit`, `review2`, `peer-review`, `evidence-register.json` and `sources.json`:
  - quotation fields: 453, at most 14 words each (median 10);
  - `context` and `full_text` fields: the reviewers' own paraphrases and locators (at most 71 words);
  - no tracked PDF, `.txt` extract or other full-text file under `docs/lab` (`docs/lab/pdf` holds only its `.gitignore`);
  - no personal email address, local user path or credential (the one `@` match is a DOI-style file name);
  - sources carry DOI, arXiv or official URLs; 360 of the register's sources record a licence.
- Not taken before the freeze:
  - `round6/`, which is frozen;
  - a `paper/v2/` reorganisation, because it holds the pre-run rows and the paid-supplement registration;
  - the concise manuscript, which needs Round 6 results;
  - `engineering/`, which engineering is cleaning up itself.

##### 12.2 Paper folder moves (owner decision 2026-12-07, branch research/paper-moves)

- Owner, relayed by the PM: "move the folder and edit the sealed records", then "dont touch the experiment regrestration".
- Owner, in the research session: `paper/v2/decision-rules.md` "Leave unedited"; root notes "Keep them in place".
- Moved with `git mv`, history kept:
  - `paper/lit` → `paper/evidence/literature`
  - `paper/peer-review` → `paper/archive/review-wave1`
  - `paper/review2` → `paper/archive/review-wave2`
  - `paper/audit` → `paper/archive/reread-audit`

  The full map and the files left naming an old path are in [process/cleanup-2026-12/path-map.md](../process/cleanup-2026-12/path-map.md). Sections 12 and 12.1 above keep the old names as a dated record.
- References were rewritten as clean prefix pairs, in every research-owned file. This covers the research specs `specs/rp-*`, which no frozen check covers, the research ledger, the paper tools (including four tools that built paths from folder names), and the Round 6 generator sources and outputs. The outputs got path-only edits; the entry hashes are unchanged and `validate_round6.py` reports 0 errors.
- Engineering-owned files change in the same merge, through chore C39's `mg_ledger repath`. No registration file cites or hashes these folders, so nothing registered changed.
- Before and after: `integrate.py` and `build_sources.py --offline` were rerun on the moved tree. The 13 views differ from the pre-move views in 4 lines, all explained by the path mapping, and the source register still has 697 works. A first run caught 4 tools that build paths from folder names (`os.path.join("lit", ...)`): `build_sources.py` had found 17 works instead of 697. They were fixed before this result.

## Merged from docs/lab/paper/final-audit.md (RP-223 wave 2, 2026-12-10)

This section holds the full text of `docs/lab/paper/final-audit.md` as it stood before RP-223 wave 2; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### RP-035 citation review and RP-036 final audit

Research lead, 2026-12-03. Scope: `manuscript.md` after the adversarial-review revision (commit aee01525) and the
second closest-work reading (`novelty-matrix.md`, 16 works). Offline only: no network, no provider calls, no product
binary runs. All run numbers were re-read from `out/paper-exp/run1/*.json(l)` and `out/paper-exp/run1/posthoc/*`
with `python -I`. Files edited in this pass: `manuscript.md`, `baseline.md` (one sentence), `novelty-matrix.md` (one
inconsistency), and this file.

> Update 2026-12-03 (later; this audit is kept as written): it describes the manuscript at commit aee01525. The
> manuscript was afterwards aligned to the 20 argument nodes (`manuscript-node-audit.md`: 52 locations, 16 ok, 20
> narrowed, 16 concessions added), and the combined thesis in `argument-map.md` is a scoped draft until C13 closes.
> The counts in §3 (88 entries, 72 literature entries, the per-reason citation list) were not re-run after that
> alignment or after the evidence grew to 366 of 460 counted links (80/80 reasons with at least 2, 76/80 with at
> least 3, 8 reasons without a counted direct link); re-run the citation check before submission. §7 item 9 is
> resolved: experiments.md X4 now says the harness was committed only after the run (deviation 8).

#### 0. Summary

| Item | Result |
|---|---|
| `RELATED-WORK-UPDATE` markers | 3 of 3 resolved and removed (l.114 contributions/§2/Table 1; l.217 §2.6; l.1036 future work 10) |
| Numbers checked against run outputs | 155 (abstract, Tables 3-6, §4.6, §5.1-5.7 text, conclusion); 0 numeric mismatches |
| In-text citations | 88 reference entries; every entry cited at least once; every author-year citation resolves to an entry |
| Citation-rule problems fixed | 2 (Hadjeres 2017 not marked as contrary; Yang and Lerch 2020 / Lerch et al. 2025 attached to a statement outside their counted reason C13-R1) |
| Documented exceptions | 1 (Allmendinger et al. 2022, contrary evidence to C14-R2 cited for the point it supports; disclosed in its reference entry and the reference-list preamble) |
| Honesty-scan edits | 2 ("quality metrics" wording in contributions and §2.4) |
| Must-fix M1-M8 | 8 of 8 done (M5 by narrowing the claim; the adversarial X4 cases remain future work) |
| Should-fix S1-S14 | 11 done, 3 partly done with the remainder disclosed (S3, S6, S14) |

#### 1. Related-work update (RP-035)

##### 1.1 Markers

| Marker | Resolution |
|---|---|
| l.114 (contributions, §2, Table 1) | Contribution 4 rewritten from `novelty-matrix.md` §4.2: comparison set N = 16; prior work named first (M6(GPT)3 for plan plus non-neural engines; StruSpec and Decomposer for LLM-written music-language code; SeraEdit for stale-source refusal and protected scopes). The remaining items are worded "not found among the sixteen systems examined": (a) a typed plan language between the LLM and seeded generative engines, marked as a design difference with LLM authorship untested and only seeded replay of the offline path tested (X1); (b) persistent workspace locks plus stale refusal in one shared store, marked **design only** because X4 tested one CLI principal with a lock flag in the submitted score and no AI actor; (c) invariance, known-groups and gaming tests of the system's own metrics, marked "not a new method"; (d) the integration, marked design. Added: "On edit safety, SeraEdit's evidence is stronger than ours: it measures false refusals, and we do not." |
| l.217 (§2.6 M6(GPT)3 / MusicAgent) | §2 rewritten: all 16 works described; M6(GPT)3 is now the closest work on the plan side (§2.1), MusicAgent is a tool-call row; §2.6 now lists only works not compared (trained end-to-end generators; abstract-only, closed, title-only or no-LLM works from the music-language search) and the null result for music21/LilyPond/Csound/ChucK/Faust/SuperCollider |
| l.1036 (future work 10) | Replaced by: check SeraEdit numbers against the SoftwareX version of record and M6(GPT)3 against its IEEE version once reachable; measure false refusals as SeraEdit does |

##### 1.2 Section 2 and Table 1

- §2 intro: N = 16 and how each group was found; 15 read in full text; SeraEdit read from the author's Zenodo deposit
  doi:10.5281/zenodo.23117392 (R1 manuscript and code), stated as **not the published version of record**.
- §2.1: new paragraphs "Code in a music language" (StruSpec, Decomposer, Okuda and Jo; StruSpec's 81.03% compiled vs
  15.98% met every hard constraint, and 23.17% vs 18.67% first-attempt success with the contract shown) and "Edits"
  (SeraEdit; its code-only plan path). M6(GPT)3 added to the plan paragraph; MusicAgent to tool calls. A closing
  paragraph states the difference from M6(GPT)3 (typed language, seeded replayable engines) and from the Strudel and
  TidalCycles works (engines write notes the LLM did not write).
- §2.3: SeraEdit stale-fingerprint refusal (E05), per-patch protected scopes, 180/180 constructed invalid patches
  rejected after one detector fix (stale 20/20, protected 20/20), 3/20 valid controls rejected, 34/110 erroneous
  refusals with one live model; no persistent lock state found in its code; no stale-but-non-conflicting case. States
  that we have no false-refusal measure. StruSpec preservation set added.
- §2.4: M6(GPT)3 listening and MusPy, StruSpec checker validation, Decomposer metrics, Okuda and Jo qualitative,
  MusicAgent none; SeraEdit constructed errors and false refusals.
- §2.5: Decomposer open Qwen3; SeraEdit offline local processing with no local LLM; hosted models for the others.
- Table 1: columns redefined as in `novelty-matrix.md` §3a ("Level of the LLM output", "Who writes the notes",
  "Seeded; replay tested"); 17 rows (MidiGenesis plus 16). The MidiGenesis X4 cell now reads "Revisions, persistent
  locks, stale refusal (design). Tested: CLI refusal of stale-token, lock-flag and invalid whole-score edits, one
  principal, no AI actor, no false-refusal measure (X4)". The definitions are given in §2.7 above the table.
- Introduction l.66-70: the design space now lists song plans expanded by non-neural engines and live-coding programs.

##### 1.3 §8, §9, references

- §8.6: SeraEdit's measured false refusals (34/110; 3/20) replace "SeraEdit's abstract".
- §9: no matched comparison with M6(GPT)3, SeraEdit, StruSpec or any Table 1 system; M6(GPT)3's listening test noted;
  StruSpec contract-before-generation result added to "plan language beats notes"; new bullet "Not that 'compiles' or
  'validates' means correct" (StruSpec 81.03% vs 15.98%); "first" bullet extended with "LLM plans with non-neural
  generators" (M6(GPT)3) and "LLM-written music-language code" (StruSpec, Decomposer, Okuda and Jo), worded "not found
  among the sixteen systems examined"; X4 bullet adds the lock-flag limit and "persistent locks across actors are
  design only".
- References added: Ding 2026 (StruSpec, engrXiv doi:10.31224/7995, preprint), Kim et al. 2026 (Decomposer,
  arXiv:2607.01849v1), Okuda and Jo 2023 (AIMC 2023, doi:10.5281/zenodo.8329764), Poćwiardowski et al. 2025 (M6(GPT)3,
  IEEE ICMEW 2025 doi:10.1109/ICMEW68306.2025.11152218; arXiv v3 read). Updated: MusicAgent (full title, EMNLP 2023
  demos, full text read), SeraEdit (read via Zenodo R1 deposit; not the version of record), ComposerX (ISMIR 2024
  pp. 669-679). Identities are those recorded in `novelty-matrix.md` §1 (checked there against arXiv, Crossref,
  OpenAlex and Zenodo); no new identity lookups were made in this pass.
- Reference preamble: states that the 16 compared systems are cited as objects of comparison and names the
  Allmendinger exception.

##### 1.4 Other files

- `baseline.md` §4.1 (P1a row): "Claude arm (C1, C2) **not run**" replaced by "ran 2026-12-03 after the EP-25 fix
  (08892d1e): 1.211896 USD of the approved 1.50 (main commits b5474266 and 4fd52255)". Both commits exist locally;
  the amount matches `docs/lab/p1/RESULTS.md` on main (0.682152 + 0.529744).
- `novelty-matrix.md` §4.1 (role-specialization row, formerly l.112 in the reviewed version) now reads: single GPT-4o
  above ComposerX on all four AudioBox-Aesthetics axes and close to CoComposer on all except PC, where CoComposer is
  ahead; this matches `counterarguments.md` C04 and manuscript §2.2. The matching "still open" item in §4.4 moved to
  "closed in this pass".

#### 2. Numbers (task a)

Sources: `x12_results.json`, `x2_runs.jsonl`, `x3_results.json`, `x4_results.json`, `attempts*.jsonl`,
`x567_results.json`, `posthoc/posthoc_genre.json`, `posthoc/posthoc_x3_levels.json`, `posthoc/posthoc_x5_losses.json`,
`posthoc/posthoc_x7_null.json`, `posthoc/decompile/*`. Recomputations (effect sizes, warning sums, file compares) were
done from those files.

| Location | Items checked | Status |
|---|---|---|
| Abstract | 11 min (prereg commit 8e671c2c at 04:36:45 UTC; first attempt 04:47:16 UTC; 10 min 31 s, rounds to 11); X1 72/72, 60/60; X2 6/24, 24/24; X3 levels 1,2,2,3, 6/6, energy 1-19%; X4 240/240, 56/80, 80/80, 8 workspaces, 0.68; X5 19/20, 2/24, 2,521; X6 5/5, 11/24; X7 0.68, 0.70, 0.66-0.74, τ 0.42, 0.56 | 24 checked, all match |
| Abstract, baseline-sourced | 110 metrics, 39 via CLI, MG-287 11 failures | match `baseline.md`/deviation 5 (not in run1) |
| §4.6 / §8.13 | 1,096 logged commands (336 + 144 + 616), all exit 0; 26.8 s (11.13 + 3.28 + 12.40); about 25 ms each; 360 unlogged analyze runs; X4 2,387 requests, 132.0 s; X4 exit codes 0 × 2,147, 4 × 56, 5 × 24, 7 × 160 | 8 checked, all match |
| §5.1 | 72/72 (Wilson 0.949-1.00), 60/60 (0.940-1.00), events identical, 24/24 briefs with 3 distinct outputs | 4, match |
| Table 3 and §5.2 | 24/24 tempo/key/metre per arm (Wilson 0.862-1.00); 72/72 metre; 72/72 duration; Wilcoxon 0 non-zero, p = 1; Newcombe ±0.138; genre 6/24 (0.120-0.449) vs 24/24; 18/72 over seeds; McNemar b = 18, c = 0, p = 7.63e-6; difference 0.75 (0.508-0.880); 19 of 24 progressive_trance; structured B01 77.838 s at 180 s | 14, match |
| §5.3 | density levels 1.6/2.2/2.8/3.4; ρ 0.879-0.893; Wilson 0.61-1.00; means 3.33/6.29/9.35; change 12.5-51.5 × pooled SD; integer levels 3.21-3.50, 6.08-6.58, 9.17-9.50, 12.04-12.96; ρ 0.972-0.975; energy ρ ≥ 0.8 in 1/6, ρ 0.26-0.89; ambient 0.125 (2.2%); four_on_floor 2.21 (18.9%); range 0.8-18.9%; 0.5-9.2 × SD; rock 13.625 → 14.625; velocity 0/6; 0-0.5 identical in all 6; 2-4 distinct outputs | 18, match |
| Table 4 and §5.4 | per class n = 80, 80 refused/accepted, Wilson 0.954-1.00, codes (stale 7 × 80, locked 7 × 80, invalid 4 × 56 + 5 × 24); 41 lock setups (6+4+5+4+6+5+4+7) all rc 0; validate 0 × 8; cluster Wilson 8/8 lower 0.676 | 10, match |
| Table 5 and §5.5 | MGL 19/20, median 1.0, min 0.993; generated 2/24, median 0.954, min 0.938; all 21/44 (0.338-0.621); 23 non-identical; 2,521 lost, 0 added, all same-pitch overlap; 02_long_watch 16; B01 302, B17 245, B23 245, B04 210, B07 171 (the five largest generated losses); `mgl.decompile.overlap` counts in 23 message files sum to 2,521; re-run `.mgl` files byte-identical to `x5/` in 44/44 | 16, match |
| Table 6 and §5.6 | 7 metric rows × 6 cells (invariance triples, lower/n, mean change, r, Holm p, pass), zeros 5 for phrase development, 13/24 velocity moves, 79% lower | 44, match |
| §5.7 | median ND 8 (5-10); 0.680 (0.645-0.714); τ 0.422; 62% below 0.5 (0.624; posthoc 0.617); median ρ max abs 0.220, chord-tone vs groove -0.220; 190/240 progressive_trance; 0.70; null mean 0.700, 95% 0.663-0.737; P(null ≤ 0.680) = 0.145 (reported 0.15); floor 0.591; τ random-random 0.556, 40%; composite vs equal weights 0.467; CI -0.288 to -0.126; other intervals within -0.353 to 0.293 | 14, match |
| Conclusion | Qualitative restatements of X1, X2 (post hoc), X3, X4, X5, X6, X7, MG-286 | match the body; no new numbers |

Notes:
- The review's reproduction note gave P(null ≤ 0.68) = 0.14; the output file has 0.1454, so the manuscript's 0.15 is
  correct.
- §5.9 exploratory numbers (P1a, MG-286 real arms, MG-375, MG-607, 62.24 USD) were checked against `baseline.md`
  §4.3 and `docs/lab/p1/RESULTS.md` (not run1 outputs): match.
- No numeric mismatch was found, so no number in the manuscript was changed.

#### 3. Citations (task b)

Method: a script listed every reference entry and searched the flattened body (Abstract to Artifact availability) for
"surname ... year"; a second pass listed every author-year token in the body. Each literature citation was then read
in context against its counted links (`claim-evidence-matrix.csv`, verdict `supports`, counted `True`) and the reason
wording in `evidence/literature/C*.json`.

- **Resolution:** 88 entries; 88 cited; 0 in-text author-year citations without an entry.
- **Compared systems (16):** ComposerX (Deng et al. 2024), ByteComposer (Liang et al. 2024), CoComposer (Xing, Plaat
  and van Stein 2025), Libretto (Xu 2026), SeraEdit (Gao 2026), MuseCoco (Lu et al. 2023), ChatMusician (Yuan et al.
  2024), IteraSong (Lu et al. 2026), Text2Score (Bhandari et al. 2026), WeaveMuse (Karystinaios 2025), DAWZY (Elkins
  et al. 2025), M6(GPT)3 (Poćwiardowski et al. 2025), MusicAgent (Yu et al. 2023), StruSpec (Ding 2026), Decomposer
  (Kim et al. 2026), Okuda and Jo (2023). Deng, Lu 2023 and Yuan are also counted links (C04-R1, C01-R1, C01-R2) and
  are cited for those reasons where used as literature.
- **Literature citations (72 entries):** every use backs a reason for which the work is a counted supporting link:
  C01-R1 (Lu 2023, von Rütte, Dai 2021), C01-R2 (Yuan, Poesia, Scholak), C01-R3 (Atil, Ouyang), C02-R1 (Wang, Zou),
  C02-R2 (Shih, Herremans and Chew 2019), C02-R3 (Dai 2020, Dai 2022, Naruse), C03-R1 (Fernández and Vico, Herremans
  2017), C03-R2 (Herremans and Chew, Wallis, Agres), C04-R1 (Deng, Qian, Dong), C04-R3 (Olausson, Du, Stechly), C05-R1
  (Yao, Gou, Schick), C05-R4 (Cemri, Zhang), C07-R1 (Kung, Berenson), C07-R2 (Pillai), C07-R3 (Gray), C07-R4 (Kung,
  Bernstein), C08-R4 (Foscarin, Hajic 2016, Mayer), C09-R1 (Haerder), C09-R2 (Maddox), C10-R1 (Kleppmann), C10-R2
  (Staab), C10-R3 (Greshake), C11-R1 (Liang 2023, Biderman; used only in Table 7 RQ11), C12-R1 (Kapoor), C12-R3
  (Birrell), C13-R1 (Yang and Lerch, Lerch), C13-R3 (Gao 2023, Jaques), C13-R4 (Agarwal, Sterne), C14-R1 (Freitas,
  Jaques), C14-R2 (Akhter, Freitas), C15-R1 (Yeh, Choi), C16-R3 (Gillick, Cancino-Chacón, Oore), C19-R2 (Yin,
  Malandrino, Velardo), C20-R1 (Trisovic, Pimentel, Samuel), C20-R3 (Dacrema, Melis, Musgrave), C20-R4 (Pineau, Raji).
- **Contrary ("but see"):** Tam et al. 2024 (C01-R2 contrary in `counterarguments.md`), Huang et al. 2024 (C04
  strongest counterargument), Hadjeres et al. 2017 (C03-R1 contrary).
- **Problems fixed:**
  1. §2.6: Hadjeres et al. (2017) was cited as second-hand evidence without a contrary marker (its counted links are
     C01-R4 and C15-R4, not C03-R1). Now "but see Hadjeres et al. (2017) ... this contrary evidence is second-hand".
  2. §2.4 (new text in this pass, taken from `novelty-matrix.md` §4.2): "perturbation testing of evaluation metrics
     is itself established ... (Yang and Lerch 2020; Lerch et al. 2025)" attached the two works to a statement outside
     their counted reason (C13-R1, "metrics capture selected constructs"). Rewritten so the citation backs only that
     reason; "not a new method" is now our own hedge without a citation.
- **Documented exception (unchanged, disclosed):** Allmendinger et al. 2022 is contrary evidence to C14-R2 in
  `counterarguments.md`, not a counted link, cited in §5.7 for the point it supports (review fix C7). Its entry and the
  reference preamble say so. Author decision whether to keep it.
- **Cosmetic, not changed:** the bibliography key for Hajic et al. 2016 is `jr2016further`.

#### 4. Consistency (task c)

- **Abstract vs body vs conclusion:** every abstract bullet matches §5 (X1-X7) and the conclusion; the abstract's
  framing (no experiment includes an LLM; LLM behaviour only exploratory) matches §1, §4.3, §7.3 and §10. The
  abstract makes no novelty claim, so the narrowed contributions do not conflict with it.
- **Contributions vs §2, Table 1, §8, §9:** N = 16 used throughout; no remaining "eleven". The persistent-lock item is
  "design only" in contributions, Table 1 and §9.
- **experiments.md vs manuscript:** all numbers agree. One wording difference, not changed (experiments.md was out of
  scope): experiments.md X4 says the invalid types were "fixed from the validator code before the run", while
  manuscript §4.1 and deviation 8 say the harness that fixes them was committed after the run. Both can be true, but
  only the commit time is evidenced. Suggest aligning experiments.md to the manuscript wording.
- **Deviations count:** manuscript §4.5 says sixteen entries (1-7 during the runs, 8-16 after the review);
  `deviations.md` has entries 1-16. Match.
- **Ledger-free:** the manuscript contains no reference to `.autonomy/ledger.json`, the research `ledger.json` or task
  ledgers. Remaining internal identifiers are study names (MG-286, MG-287, MG-375, MG-607, P1a, EP-25) used as
  evidence labels, and the status line names RP-036 (to be removed with the other status text before submission).

#### 5. Honesty scan (task d)

Terms searched: first, better, quality, improv, novel, listen, state of the art, outperform (body; reference titles
excluded).

| Term | Uses | Verdict |
|---|---|---|
| first | "first run", "first draft", "first analysis", "first lead track", "first attempt", "first-attempt success", "not claims to be first", §9 "Not 'first' anything" | All literal or negated; no priority claim |
| better | l.85 negated; §3.2 literature reason wording (C02-R1) and "not test whether LLM-written MGL is better"; §5.7 "no better and no worse than a random ranking", "does not show ... better music"; §9 negated | OK |
| quality | abstract and §1 "no claim about musical quality"; §3.7, §5.6, §5.8, §9 "not quality measures"; contributions and §2.4 "symbolic quality metrics" | **Changed** to "symbolic metrics ... used as quality diagnostics (not quality measures)" in contributions and §2.4 |
| improv | §9 "Not that tools improve outcomes" | OK |
| novel | contributions "Any novelty lies in the combination" | OK, hedged |
| listen | all state that no listening was done, or describe other systems' listening tests | OK |
| state of the art, outperform | none in the body | OK |

#### 6. Adversarial review status (task e)

##### Must-fix

| ID | Status | Where |
|---|---|---|
| M1 genre failure, "fully reads", 24 presets | Done | Abstract X2; §4.3 (19 of 24 progressive_trance); §5.2 post hoc genre; §5.6 MG-287 paragraph; §7.2; §8.2; deviations 6 and 12 |
| M2 X5 losses | Done, with a correction to the review: the losses are not silent. The decompiler emits `mgl.decompile.overlap` with exact counts (sum 2,521); the run log truncated it. All lost events are same-pitch overlaps; the engine-track explanation is withdrawn; MIDI re-import and tempo/metre maps disclosed as not run | Abstract X5; §5.5; §8.12; §10; deviation 14; future work 6 |
| M3 X7 interpretations | Done | Abstract X7; §5.7 post hoc references; §9; §10; deviation 16 |
| M4 X3 truncation | Done (post hoc integer levels, effect sizes, energy thresholds) | Abstract X3; §5.3; §7.4; §10; deviation 13; future work 5 |
| M5 X4 claim | Done by narrowing the claim (no AI actor, one principal, lock flag, 56/80 schema refusals, cluster bound 0.68); the adversarial cases were not run and are disclosed | Abstract X4; contributions; §5.4; §7.2; §8.5; §9; Table 1; deviations 7, 15; future work 4 |
| M6 title, framing, Table 1 | Done (title; contribution split design/tested; Table 1 columns redefined in this pass) | Title; abstract; contributions; §2.7 Table 1 |
| M7 novelty gaps | Done in this pass (SeraEdit via R1 manuscript and code; M6(GPT)3 and MusicAgent in full; music-language category searched, 3 works added) | §2; contributions; §9; references. Residual: version-of-record checks (future work 10) |
| M8 causal attribution | Done ("No ablation tested whether the plan/engine separation causes any of these results") | §10; §9 |

##### Should-fix

| ID | Status | Where |
|---|---|---|
| S1 internal preregistration, X4 harness timing | Done | §4.1; deviation 8 |
| S2 deviations D1-D4, D7 | Done | §4.5 entries 8-16; §4.6 wording on logging |
| S3 accent alignment misassignment; null control; graded degradation | Partly: misassignment and "5 of 5; 2 misassigned; 1 unmeasurable" done; null-perturbation control and graded degradation not run, disclosed | Abstract X6; §5.6; §7.1; future work 7 |
| S4 correlation intervals | Done | §5.7 post hoc; §7.4 |
| S5 response magnitudes | Done | §5.3; §7.4 |
| S6 environment perturbation; fixture authorship | Partly: no perturbation run, stated explicitly; fixture authorship stated | §5.1; §4.3; future work 7 |
| S7 citation fixes C1-C9, C11 | Done (C1 moved to Table 7 RQ11; C2 hosted APIs; C3 PopMNet caveat; C4 Naruse alone; C5 split; C6 removed; C7 "consistent with"; C8 citation after the first clause; C9 now explicit "but see"; C11 "strong") | §2.2, §2.6, §3.2, §5.1, §5.6, §5.7, §5.8, §7.1, Table 7 |
| S8 metric count provenance in abstract | Done | Abstract l.19-20; §3.7; §8.9 |
| S9 "CoComposer's Table 2"; reconcile files | Done; `novelty-matrix.md` aligned in this pass | §2.2; §9; novelty-matrix §4.1 |
| S10 citation padding | Done (one citation per mechanism) | §3.4; §3.6 |
| S11 builds of exploratory runs; baseline note | Done; `baseline.md` §4.1 fixed in this pass | §5.9; baseline.md P1a row |
| S12 X2 design flaw | Done | §7.2 |
| S13 zero differences in Table 6 | Done | Table 6; §5.6 |
| S14 systems numbers | Partly: wall times reported; project sizes, memory and build time not measured, disclosed | §4.6; §8.13 |

#### 7. Remaining author decisions (task f; not filled)

1. **Statement on AI assistance** (`## Statement on AI assistance`, placeholder). The review notes that fixtures,
   analysis and much of the text were produced by an AI research session (§4.3 already says the EP pilot plans were
   written by Claude Code). The wording must follow the target venue's policy.
2. **Repository URL** (header l.10 and Artifact availability: "[URL withheld for review]").
3. **Authors and affiliations** (header placeholder).
4. **Target venue** and its anonymisation rules (the status line, internal study IDs and file names may need removal).
5. **Release tag** is on hold (Artifact availability); whether to tag a release for the artifact is an owner decision.
6. **Allmendinger et al. 2022**: keep as a disclosed exception or drop the sentence.
7. **M6(GPT)3 citation year**: cited as 2025 (IEEE ICMEW) although the read version is arXiv v3 (first posted 2024);
   confirm against the IEEE version before submission.
8. **SeraEdit**: cited from the R1 manuscript; check the cited numbers against the SoftwareX version of record when
   it is reachable (future work 10).
9. **experiments.md X4 wording** ("fixed ... before the run") vs manuscript §4.1; align if experiments.md is shipped.
10. **Open experiments the review asked for** (not author decisions but open before a stronger claim): adversarial X4
    cases (stale-but-non-conflicting, lock clear plus edit, non-person `lock_change`, unlocked edits under locks,
    randomised order, AI actor); X6 null-perturbation control; X1 environment perturbations; X5 MIDI re-import.
11. **C13 and the combined thesis** (added 2026-12-03): C13 is open (RP-130, RP-150 wait on an OpenAlex search
    rerun), so the abstract and §1 thesis wording stay a draft until it closes.

#### §3 recount 2026-12-03

Research lead, 2026-12-03 (later). The §3 citation check re-run on the current `manuscript.md` (after the
argument-node alignment, RP-002 T026/T060); §3 above is kept as history for commit aee01525. Offline, `python -I`.
Same method as §3: every reference entry was parsed (first-author surname, year, DOI/arXiv/URL); the flattened body
(Abstract up to References) was searched for "surname ... year"; a second pass listed every author-year token in the
body (HTML comments stripped) and checked it against the entries. Each entry was resolved to `bibliography.bib`
(DOI, arXiv eprint or URL, else bibkey surname+year checked by hand) and to `evidence/literature/*.json` work keys, and its counted
links were read from `claim-evidence-matrix.csv` (verdict `supports`, counted `True`; work key or bibkey). Uses were
mapped to reasons by the nearest `<!-- node: Cxx -->` markers and, where no marker was adjacent, by reading the
sentence against the reason wording.

- **Resolution:** 88 entries (84 at aee01525 plus M6(GPT)3, StruSpec, Okuda and Jo, Decomposer; MusicAgent entry
  reworded); 88 cited. **1 in-text author-year citation without an entry: Khatua et al. 2026** (§2.2, C04-R4; the
  work is in `bibliography.bib` as `Khatua2026cooperbench` and is a counted link, but the reference list has no
  entry). Add the entry.
- **Against bibliography.bib / lit:** 72 entries resolve to `bibliography.bib`; 11 resolve only to a `evidence/literature/*.json`
  work (Atil 2024, Du 2024, Ouyang 2025, Pillai 2014, Tam 2024, Velardo 2016, and the compared systems Liang 2024,
  Poćwiardowski 2025, Xing 2025, Xu 2026, Yu 2023); 5 resolve to neither and carry their disclosed identity note
  (Allmendinger 2022 from `counterarguments.md`; Elkins 2025, Karystinaios 2025, Kim 2026 (Decomposer), Okuda and
  Jo 2023 from `novelty-matrix.md`). Note: `Kim2026the` in the bib is a different work (HPCA 2026), not Decomposer.
- **Compared systems (16):** unchanged set (Deng, Liang 2024, Xing, Xu, Gao 2026, Lu 2023, Yuan, Lu 2026, Bhandari,
  Karystinaios, Elkins, Poćwiardowski, Yu, Ding, Kim 2026, Okuda and Jo). Deng, Lu 2023, Yuan, Bhandari, Ding, Gao
  2026 and Lu 2026 are also counted links.
- **Literature entries (72):** 63 used for a reason where the work is a counted supporting link; 3 contrary ("but
  see": Tam 2024, Huang 2024, Hadjeres 2017); 1 disclosed exception (Allmendinger 2022); **5 new problems** (below).
- **Per reason (counted uses):** C01-R1 (Lu 2023, von Rütte, Dai 2021), C01-R2 (Yuan, Poesia, Scholak), C01-R3
  (Lu 2023, Bhandari), C02-R1 (Wang, Zou), C02-R2 (Shih, Herremans and Chew 2019), C02-R3 (Dai 2020, Dai 2022,
  Naruse), C03-R1 (Fernández and Vico, Herremans 2017, Herremans and Chew), C03-R2 (Herremans and Chew, Wallis,
  Agres), C04-R1 (Deng, Qian, Dong), C04-R3 (Olausson, Stechly), C05-R1 (Yao, Gou, Schick), C05-R4 (Cemri, Zhang),
  C07-R1 (Kung, Berenson), C07-R2 (Haerder, Kung, Bernstein), C07-R3 (Gray), C08-R4 (Foscarin, Hajic 2016, Mayer),
  C09-R1 (Haerder), C09-R2 and C09-R3 (Maddox), C10-R1 (Kleppmann), C10-R2 (Staab), C10-R3 (Greshake), C11-R1
  (Liang 2023, Biderman), C12-R1 (Kapoor), C12-R3 (Birrell), C13-R1 (Yang and Lerch, Lerch), C13-R2 (Yang and Lerch),
  C13-R3 (Gao 2023, Jaques), C13-R4 (Agarwal, Sterne), C14-R1 (Freitas, Jaques), C14-R2 (Akhter, Freitas), C15-R1
  (Yeh, Choi), C16-R3 (Gillick, Cancino-Chacón, Oore), C19-R2 (Yin, Malandrino), C20-R1 (Trisovic, Pimentel,
  Samuel), C20-R3 (Dacrema, Melis, Musgrave), C20-R4 (Pineau, Raji). Not cited in the body although counted:
  C04-R4 (Khatua, see above).
- **Changes against §3:** C01-R3 lost Atil and Ouyang (moved to §5.1, see problems); C04-R3 lost Du; C19-R2 lost
  Velardo; Pillai (C07-R2 in §3) is no longer a counted link; Bernstein 1987 now backs C07-R2 (deferred update)
  instead of C07-R4; C12-R1 (Kapoor) and C13-R2 (Yang and Lerch) are now listed explicitly.
- **New problems (not fixed here; this pass edits only final-audit.md):**
  1. Atil et al. 2024 and Ouyang et al. 2025 (§5.1, C20 note on LLM run-to-run variation) are recorded only as
     contrary entries (Atil: C03-R4, C11-R4, C20-R1; Ouyang: C20-R1), not counted links, and are cited without a
     contrary marker.
  2. Du et al. 2024 (§2.2, critic sentence with Olausson and Stechly) is a contrary entry to C06-R3, not a counted
     link.
  3. Pillai et al. 2014 (§3.6, atomic commit "when correctly implemented") is a contrary entry to C07-R2, C09-R1 and
     C09-R2; the sentence uses it as a caveat, so mark it "but see" or as the disclosed contrary use.
  4. Velardo et al. 2016 (§9, similarity screening) is `partial` (not counted) for C19-R2.
  5. Khatua et al. 2026 has no reference entry (see Resolution).
- **Cosmetic, unchanged:** the bibliography key for Hajic et al. 2016 is still `jr2016further`.

##### §3 recount follow-up 2026-12-03
All five citation-rule findings above are fixed in manuscript.md: Khatua 2026 reference entry added (89 entries); Atil/Ouyang, Du, Pillai and Velardo now cited with explicit contrary markers matching their lit entries.

## Merged from docs/lab/paper/manuscript-node-audit.md (RP-223 wave 2, 2026-12-10)

This section holds the full text of `docs/lab/paper/manuscript-node-audit.md` as it stood before RP-223 wave 2; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### Manuscript-node audit (RP-002 T026, FR-008 / SC-005), 2026-12-03

Scope: docs/lab/paper/manuscript.md (research/paper worktree) against docs/lab/paper/argument-nodes/C01-C20.md
(Claim (final), Warrant, Qualifiers, Strongest counterargument/Response, Experiments). Test per spec.md Clarifications
(CHK007/CHK011): every assertion maps to a node field, keeps the bounding qualifiers, does not widen scope, does not turn
"can"/design rationale into a measured result, adds no quality claim. Each aligned sentence or paragraph carries
`<!-- node: C## -->`; C13 sentences carry `<!-- node: C13 (open) -->`. §3 file:line facts were not changed.

Counts (52 locations): ok 16, narrowed 20, added 16. SC-005 after the edit: 0 sentences exceeding their node (by this
audit). Abstract and §1 thesis wording are left to T029.

| # | Claim | Manuscript location | Verdict | Old -> new |
|---|---|---|---|---|
| 1 | C01, C07, C20 | §1 p1 | narrowed | "These choices affect validity, control, reproducibility and safety" -> "can affect" |
| 2 | C01, C02, C07 | §1 p2 | narrowed | revision checks "detecting edits invalidated by intervening commits" -> "..., at the granularity checked" |
| 3 | C01, C20 | §1 Contributions 4, bullet 1 | ok | design difference; X1 one machine, research-authored plans |
| 4 | C07 | §1 Contributions 4, bullet 2 | ok | design only; X4 one principal, lock flag |
| 5 | C13 (open) | §1 Contributions 4, bullet 3 | narrowed | "used as quality diagnostics" -> "diagnostics of selected constructs" |
| 6 | C01 | §2.1 Text2Score | narrowed + added | "matched comparison ... in its favour" kept, plus ComposerX valid for half the prompts but matched key and time signature on every valid output (key significantly above the plan route); mechanism not isolated; general statement limited to "trained executors and mainly validity and bar bookkeeping" |
| 7 | C03 | §2.1 M6(GPT)3 | added | complementarity unmeasured: only comparison is M6(GPT)3's listening test (hand-picked pieces, 23 listeners, no significance test) |
| 8 | C04 | §2.2 roles | narrowed + added | "role prompts partition a task into subproblems that a single prompt handles less completely" -> "a partition that one agent can also follow"; added: separate agents gained only conditionally, parity or loss at matched budgets/workloads; music comparisons mixed and unmatched |
| 9 | C06 (C04-R3) | §2.2 critic sentence | ok | "exposes errors mainly when it brings information ..." with Huang but-see |
| 10 | C13 (open) | §2.4 | ok | metrics capture selected constructs |
| 11 | C01 | §3.2 attributes | narrowed + added | "the one comparison with direct LLM note writing is a preprint on 21 prompts" -> "two preprints whose mechanisms are not isolated (Lu et al. 21 unmatched prompts; Text2Score)"; added the C01 claim boundary: advantage mainly validity and bar-duration/bar-count bookkeeping; plan-free LLM reads key/time signature as well; checking or verifier training raises adherence without a plan; brief-to-plan fidelity lossy and unmeasured; compiler advantage untested |
| 12 | C01 | §3.2 typed checks | narrowed | "constraining output to a typed language removes whole classes of such errors" -> "typed output exposes such errors to a validator" (MGL validates, it does not constrain decoding) |
| 13 | C02 | §3.2 hierarchy | narrowed | "Hierarchical ... generation ... is associated with better whole-song structure" -> "In trained symbolic generators, ..."; added few, unreplicated, unvalidated measures, no test of LLM-written form plans |
| 14 | C02, C15 | §3.2 themes | narrowed | "make their recurrence controllable and measurable" -> "countable by construction; recurrence is not development" |
| 15 | C02 | §3.2 boundaries | narrowed | "In real songs" -> "In real pop songs" |
| 16 | C17 | §3.2 end | added | section plans state targets checkable outside the generator; LLM-authored plans' effect on adherence or music untested |
| 17 | C03 | §3.3 engines | narrowed + added | "explicit parameters ... have been followed with measured correspondence" -> "In small studies, some explicit parameters ... shifted output as intended; parameters interact; checks certify compliance, not quality"; added: written constraints hold by construction at hand-encoding cost; measured gains mostly need training; checked/verifier-trained LLM never compared |
| 18 | C10 | §3.4 reasons | narrowed + added | default-deny "block exfiltration paths" -> "..., provided the allowed hosts do not relay or redirect"; added: can reduce unnecessary disclosure; minimization does not bound inference; after consent the provider receives what is sent under its retention |
| 19 | C12 | §3.4 reasons | narrowed + added | "refusing automatic resend prevents silent duplicate, billable execution" -> "avoids silent duplicate execution"; added: caps/shares/at-most-once bound spend by construction, cost completion and throughput, miss normally ended incomplete runs, no predictability gain measured |
| 20 | C11 | §3.4 reasons | added | contract, capability checks, per-call records can make comparisons of stated configurations more interpretable, not local vs hosted; untested |
| 21 | C07 | §3.6 commit-time validation | added | "... only at the granularity of what is checked" + "and it misses write skew (Berenson et al. 1995)" |
| 22 | C07 | §3.6 refusal leaves state unchanged | added | only at checked granularity; costs refused valid proposals (unmeasured); section locks guard only section metadata at commit, edits to a locked section's notes pass (verified at the pin: src/orchestration/state.cpp:363-368) |
| 23 | C09 | §3.6 recovery/history | narrowed | "Logged transactions with crash recovery return storage to the last ... state" -> "are designed to return ..., provided device, file system, fsync handling and transaction scope behave as assumed"; "revision history supports reconstruction of earlier states" -> "keeps earlier stored states addressable; records changes, not causes; restoring is not regenerating"; no experiment tests recovery, restoration, branching or transfer |
| 24 | C13 (open) | §3.7 metrics | added | each needs a matched reference, can be exploited under strong optimisation; system-level agreement with listeners does not license judging the individual candidates MidiGenesis ranks |
| 25 | C14 | §3.7 ranking | ok | score-first within a front, 64 evaluations (code facts unchanged) |
| 26 | C08 | §3.8 export | added | neither deterministic nor lossless roundtrip claimed |
| 27 | C20 | §5.1 X1 | added | LLM results recorded, not reproducible; repetition on one machine is not replication, robustness or correctness |
| 28 | C01, C17 | §5.2 X2 | ok | ceiling, no LLM; genre 24/24 vs 6/24 post hoc |
| 29 | C03, C16 | §5.3 X3 | added | in a deterministic engine parameters make attributes settable and measurable by construction; targets are hand-set style- and tempo-relative ranges |
| 30 | C07 | §5.4 X4 | ok | scope paragraph already matches the node's Experiments field |
| 31 | C08 | §5.5 X5 | narrowed | "Such counts only moderately track human-judged severity" -> "differ between diff tools and between metrics and only moderately track ...; our counts hold for one canonical comparison (note events) only" |
| 32 | C13 (open), C15 | §5.6 X6 | ok | construct checks only |
| 33 | C14 | §5.7 X7 | added | Pareto retention only when a few objectives genuinely conflict and the pool populates the front; X7 missed the condition (near-unrelated objectives, pools of 10, weights never varied), shows nothing a few weightings would miss |
| 34 | C06 | §5.8 MG-286 | added | no experiment tests revision; literature supports bounded revision only with a sound, reviser-invisible check, model-dependent gains, resampling competitive; product reviser reseeds a window against distance from the song's own median (revision_specialist.cpp:192-214, localization.cpp:136-147, both verified at the pin), studio runs one pass, multi-round loop test-only (node code alignment at origin/main, not re-verified at the pin) |
| 35 | C13 (open) | §5.8 MG-287 | added | product's evolutionary search iterates selection, so exploitation remains a live risk |
| 36 | C05 | §5.9 tools | narrowed + added | "classified by inspection" -> "classified coarsely by inspection"; added: musical diagnoses untested, a small model calling tools itself gave more wrong answers, validators err both ways |
| 37 | C04 | §6 Table 7 RQ04 | narrowed | "budget-matched single-agent ... baselines" -> "a budget-matched single agent following the same role partition, and ..." |
| 38 | C11 | §6 Table 7 RQ11 | added | results compare stated configurations, not local vs hosted (needs the same open weights both ways) |
| 39 | C18 | §6 Table 7 RQ18 | added | arms could check album-level constraints, not perceived coherence, heard links or diversity |
| 40 | C19 | §6 Table 7 RQ19 | added | even then the screen sees only user-chosen references |
| 41 | C15, C13 (open) | §7.1 circularity | added | checks are guards needing human-referenced bands; MidiGenesis bands self-calibrated, show consistency with the engine's output, not human practice |
| 42 | C04, C07, C09, C10, C11 | §8 item 7 | narrowed + added | "the only in-domain comparison found is contrary (Xing et al.)" -> "the in-domain comparisons found are mixed and unmatched, and the one single-agent comparison favours the single agent on an automatic aesthetics predictor"; added C10 design rationale, C09 designed not measured |
| 43 | C01 | §9 plan bullet | ok | |
| 44 | C04 | §9 roles bullet | ok | |
| 45 | C05 | §9 tools bullet | ok | |
| 46 | C13 (open), C14 | §9 metrics bullet | ok | |
| 47 | C20 | §9 determinism bullet | ok | |
| 48 | C10 | §9 privacy bullet | ok | |
| 49 | C07 | §9 edit-safety bullet | ok | |
| 50 | C19 | §9 originality bullet | narrowed + added | "Similarity measures can flag possible overlap" -> "near-literal overlap with stated references, at an error rate we did not measure"; added: neither provenance nor screen traces material an LLM imports from training data; labels are user declarations checked for form |
| 51 | C20 | §10 conclusion | narrowed + added | "recorded derivation trails let reviewers inspect how results were produced" -> "make it possible ..., which does not mean that they do"; added LLM results recorded, not reproducible |
| 52 | all | Abstract | ok (unchanged) | left to T029; no sentence exceeds a node (no quality claim; X1-X7 numbers match node Experiments fields) |

#### Contradictions and open points not resolved here

1. argument-map.md `## Combined thesis` says the system is "more controllable, checkable, re-executable ... and safe
   to edit" (comparative). No node supports a comparative gain (C01 "should", C07/C09/C10/C11 design rationale,
   C20 one machine). T029 should replace it (draft below).
2. C01 Claim says "the compiler is untested"; manuscript §3.2/Table 2 say MGL compile is tested-repo, tested-X1,
   tested-X5. evidence/literature/C01.json shows the intended meaning is "compiler advantage untested"; the manuscript uses that
   reading. Suggest the C01 owner reword to "the compiler's adherence advantage is untested".
3. §5.8 cites Jaques et al. 2017 for "a proxy can rise while the target falls"; C13 R3 lists Gao et al. and Wu et al.
   2026, and C13's Qualifiers say KL-anchored pressure (Jaques's method family) reported listener gains. Not edited
   (citation rule: counted links only; C13 open). Re-check when C13 closes.
4. Two added concessions are uncited because their sources are not in bibliography.bib: C05 "a small model calling
   tools itself gave more wrong answers" (Llama-3.1-8B GSM8K) and C04 "parity or loss at matched budgets"
   (CooperBench, Tran and Kiela, OneFlow). Lead: add the counted links to the bibliography or keep them uncited.
5. C06 code facts: "studio runs one pass, multi-round loop test-only" is the node's origin/main code alignment
   (coordinator.cpp:39, 122-127, 641-657), not re-verified at the pin f30c9b8d; the reseed and self-median lines were
   verified at the pin.
6. Table 2 and §3.9 keep the product component name "Originality screening"; C19's title says the screen is not an
   overlap-risk assessment. Wording kept because it names a component; the §9 bullet now carries C19's limits.

#### Draft combined-thesis paragraph for T029 (not applied; C13 open)

MidiGenesis places a typed, deterministic, transactional substrate between a general-purpose language-model planner
and the notes. On its deterministic offline path this substrate can make explicit musical targets checkable outside
the generator (plan fields; section, motif and harmony targets; timing, density and velocity parameters), can refuse
edits that are stale or touch locked units at the granularity it checks, can re-execute a realisation from a recorded
plan and seed on one machine and build, and can make cost and network boundaries explicit by design. Each property
rests on literature by analogy or on design rationale, plus seven offline tests that include no language model.
Whether LLM-written plans beat direct note writing, whether roles or tools help, and how models compare remain
untested; LLM outputs are recorded, not reproducible. Symbolic metrics serve as diagnostics of selected constructs
(C13, open), so the thesis claims no better music, quality or listening benefit.
<!-- node: C01, C02, C03, C07, C10, C11, C12, C13 (open), C15, C16, C17, C20 -->

## Merged from docs/lab/paper/v2/factcheck-brief.md (RP-223 wave 2, 2026-12-10)

This section holds the full text of `docs/lab/paper/v2/factcheck-brief.md` as it stood before RP-223 wave 2; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### Paper v2 fact-check brief (RP-184; run after sections 5-7 are filled, before the red team answers are merged)

Check every number and every outcome statement in the filled Paper v2 sections 5-7 against the Round 6 evidence pack.
You are a verifier, not an editor: report, do not fix. Two agents run the same brief independently (A and B); the
lead compares their reports.

#### Inputs

- Filled `docs/lab/paper/v2/sections-5-7-draft.md` and the unfilled version at the RP-184 commit (to know which
  spans were placeholders: `git show <RP-184 commit>:docs/lab/paper/v2/sections-5-7-draft.md`).
- `docs/lab/paper/v2/placeholders.md` (token to schema field and producer).
- The evidence pack under `docs/lab/engineering/rounds/round6/`: `evidence-release/release-manifest.json`,
  `family-table.json`, `claim-table.md`/`.json`, `tables/`, `evidence-build.json`, the R6-243 reproduce report
  (`.autonomy/evidence/<MG>/reproduce-report.json` on main) and `results/E-NN/{result.md,manifest.json,deviations.md}`.
- The filled `docs/lab/paper/v2/regrade-worksheet.csv` and `deviation-log.md`.

#### Method

1. Diff the unfilled and filled draft. Every span that replaced a placeholder is a check item: look up the token's
   field in the named source and compare. Equal means the same value with the same rounding rule the pack's tables
   use; a reformatted value (for example one printed with fewer digits) is equal only when it matches the
   pack's printed table.
2. Every number in the filled text that did not come from a placeholder is a check item too: it must be a frozen
   constant (a threshold, alpha, member count, seed) found in `experiments-r6.md` or `decision-rules.md`, or a round 2
   grade count from claim-strength.md (git history, 9b6750ccc, `docs/lab/paper/archive/review-wave1/`). Anything else is `unsourced`.
3. For each entry, the kept branch must match: outcome (support, null, contrary, not_estimable, not_run), the
   predicate on the Holm-adjusted p, the claim-table status, fallback use (deviations.md), the E39 label and the E26
   identity for the entry. A branch that does not match the pack is `wrong_branch`.
4. For each claim and family reason in section 6, recompute the grade from the filled worksheet with
   `decision-rules.md` (G-1, G-2, C-1) and compare. A mismatch without a deviation row is `wrong_grade`.
5. Confirm the reproduce outcome is `reproduced`; if it is `differs`, every number downstream of the first difference
   is `unverified`.

#### Output

`docs/lab/paper/v2/factcheck/report-<A|B>.json` (create the folder; commit nothing): one item per check with
`{"span": "<text>", "location": "<section/line>", "token": "<placeholder or null>", "source": "<file:field>",
"pack_value": "...", "paper_value": "...", "verdict": "equal|differs|unsourced|wrong_branch|wrong_grade|unverified"}`,
then totals per verdict. Pass: zero items other than `equal` in both reports.

#### After the fact check (lead)

Differences are corrected to the pack value (the pack is the source) and the rules are re-applied (decision-rules.md
C-4); a correction that changes a kept branch or a grade is re-checked by one more run of this brief.

#### Forbidden

No edits to the paper, the pack or the rules; no recomputation of statistics from raw data (compare with the pack
only); no provider calls; quote at most 15 words of any source.

## Merged from docs/lab/paper/v2/redteam-brief.md (RP-223 wave 2, 2026-12-10)

This section holds the full text of `docs/lab/paper/v2/redteam-brief.md` as it stood before RP-223 wave 2; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### Paper v2 blind red-team brief (RP-184; run after sections 5-7 are filled)

You are a blind red team reviewing the Round 6 results sections of the MidiGenesis paper (Paper v2). Find what a
demanding referee would object to in how the results are reported and what they are said to show. You are not the
authors' advocate. Record an objection the text already answers as answered. Launch one agent per lens; agents work
independently and do not see each other's output.

#### Lenses (one agent each)

1. **stats**: multiplicity, Holm families, one-sided primaries, minimum detectable effects, clustering, intervals,
   specification-curve labels, nulls worded as absence.
2. **mir**: whether each metric measures the construct the text names; planted labels and trivial controls.
3. **systems**: evidence build, reuse key, reproduction, determinism, what "one machine" limits.
4. **agents**: recorded LLM data versus mechanism results; whether any sentence reads a model result into an offline
   engine result.

#### Inputs (read only these)

- The filled `docs/lab/paper/v2/sections-5-7-draft.md` (one branch kept per entry), as handed to you by the lead with
  the bracketed branch labels and the "Grade: ..." rule references removed (`redteam/input.md`).
- The evidence pack: `docs/lab/engineering/rounds/round6/evidence-release/` (release-manifest.json, claim-table.md,
  family-table.json, tables/, README.md) and the result directories `docs/lab/engineering/rounds/round6/results/E-NN/`.
- The frozen entries `docs/lab/round6/experiments-r6.md` (design, units, predicates and back-to-the-paper texts).
- `docs/lab/paper/assertionoutline.md` for the claim and reason wording.

#### Blinding (do not read)

- `docs/lab/paper/v2/decision-rules.md`, `regrade-worksheet.*`, `README.md` and `deviation-log.md` (they state the
  grading rationale and expected branches; you judge the text against the evidence, not against the rules).
- Earlier review answers (`answers-*.md` of both review waves, git history, 9b6750ccc) and claim-strength.md (git history, 9b6750ccc, `docs/lab/paper/archive/review-wave1/`).
- Any other red-team agent's output.

#### Method

1. For each entry reported in sections 5.1 and 5.2, compare the kept branch with the pack: outcome, adjusted p,
   predicate, interval, n, MDE, deviations.md and the E39 label. Note any sentence that says more than the outcome.
2. For each claim in section 6, ask whether the stated grade change follows from what section 5 reports and whether
   the narrowed wording drops something a referee would still expect stated.
3. Look for: nulls worded as "no effect"; supports worded as quality or listening claims; model claims from mock or
   offline arms; a not_run or not_estimable reported as null; a fragile primary cited without its label; a reused
   result whose reuse key does not match; silent omission of a registered entry.
4. Rate each objection major or minor. Major: if unanswered, a referee would reject the claim or the section.

#### Output

One JSON object per objection, appended to `docs/lab/paper/v2/redteam/objections-<lens>.jsonl` (create the folder;
commit nothing, the lead commits): `{"id": "<lens>-NN", "lens": "...", "target": "<section, entry or Cnn-Rk>",
"severity": "major|minor", "objection": "...", "evidence": "<file:field or file:line>", "would_answer": "..."}`. Quote
at most 15 words of any source. Then a summary under 150 words: counts by severity and target.

#### After the red team (lead)

Each objection receives an answer code as in RP-179/RP-180 (a: rebutted with verified evidence; b: narrowed; c:
conceded). A major objection left unanswered sets its reason to D (decision-rules.md C-4). Answers that change wording
beyond a kept branch are logged in `deviation-log.md`.

#### Pass criterion

The red team is complete when all four lenses have reported. Paper v2 passes the red team when every objection has a
recorded answer code (a, b or c) and no major objection is left unanswered; otherwise the affected reasons are graded D
(C-4) until answered.

#### Forbidden

No provider calls or paid searches; no edits to the manuscript, the pack, the frozen entries or the rules; no new
experiments; no invented numbers (cite only fields present in the pack).
