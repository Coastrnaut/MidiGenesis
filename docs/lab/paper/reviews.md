# Reviews of the research: one record

Status: DRAFT for the REV-16 consolidation. Research, 2026-12-09. This is file 8 of the 11 final research documents
planned in [../research-review-audit/rev06-16-internal-paper-plan.md](../research-review-audit/rev06-16-internal-paper-plan.md)
(section 6.1, row 8). It summarises every review of the research: the advisory review of 2026-12-07 and its
REV-01..REV-18 items, the follow-up audits, the literature red teams and the earlier review waves.

The working files named below will be deleted at the documentation cut. Each one is cited with the commit that holds
it, so it stays readable from git (`git show <sha>:<path>`).

This draft changes no ledger, registration, grade, claim, manuscript or MG/RP id. It was written from committed
files only. Pin: research/paper at 9515a2225.

## How to read this record

- **Severity.** The advisory review graded its 18 items P0 (evidence or publication integrity), P1 (major scientific
  revision) and P2 (useful improvement). Most REV audits did not grade their own findings by severity. Where they did
  not, the findings are given as counts by verdict, and this is said.
- **Dispositions.** *Fixed* names the commit. *Deferred* names the id or the study it went to. *Rejected* gives the
  reason. *Open* names what is still owed. "Closed" alone is never used.
- **Superseded.** Some items were replaced by owner decisions of 2026-12-09: RC1 is exploratory and internal (G1),
  certificates became a baseline-readiness note (G2), the holdout stays sealed (G3), a new 400 USD study follows the
  Round 8 reengineering (G6). The G codes are those of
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
| REV-04 | P0 | 2026-12-07/09 | 5a561c6e2, 6b2069231 | 19 of 27 X8 numbers verifiable; 6 rest on a lost raw record | Disclosure applied; limitation stays |
| REV-05 | P0 | 2026-12-07 | f01559fe7 | 40 manuscript narrowings; no comparative or quality overclaim left | Done |
| REV-06 | P1 | 2026-12-09 | bc2552cc3 | Manuscript reframed as an internal RC1 exploratory report | Applied; closeout check owed |
| REV-07 | P1 | 2026-12-07 | 2cb5b5766 | Closest-work matrix 134 of 139 cells verified; no unsupported "first" | Done |
| REV-08 | P1 | 2026-12-07 | 325fa8624 | Toulmin record for 80 reasons: 5 are background, not support | Done |
| REV-09 | P1 | 2026-12-09 | 026197f34, ce69d9197 | 392 links, 317 works, 196 direct; only 23 links study LLMs on symbolic music | Mostly done; 1 item open |
| REV-10 | P1 | 2026-12-09 | bc2552cc3, 55b47fcd7 | RC1 outcomes are mostly scored by product code; oracles designed for the new study | RC1 gaps disclosed; study items placed in Round 8 |
| REV-11 | P1 | 2026-12-09 | 2eb716696, a5ea7a526 | Limitations register for 42 entries, outcome columns empty until the runs end | Post-run; closeout blocker |
| REV-12 | P1 | 2026-12-09 | 3a90162ba | About 116 of 124 metrics have no construct-validity evidence | Disclosed; gaps go to CS-8 |
| REV-13 | P1 | 2026-12-09 | d34f99702, 32c168faf | The build is not byte-reproducible; Track C1 passes | C done; A and B post-run |
| REV-14 | P1 | 2026-12-09 | aa06b19fc, 7feede747 | 10 candidate studies ranked; CS-1 is the owner's primary | Draft; closeout blocker |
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
  source traceability and the Round 6/7 migration. It did not build the project, open the holdout or read the private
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
  summary rerun (SOURCES.md at badcabdb4). Open: the empty `neto2026.pdf` in MG-doc (owner's private repository).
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
- **Dispositions.** Fixed: all record corrections (a6f090f39); 113 reason narrowings in the wording_log (the logs
  count 115, a gap REV-17 noted). Rejected as engineering tasks, with reasons: C12-R3 already fixed at 185e8261b,
  C10-R1 covered by E15, C03-R4 is a wording fix. Deferred to REV-09: the two links with no review.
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
- **Headline.** X8's main counts hold on committed files; the repair-turn split cannot be re-checked.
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
- **Working file.** `rev06-manuscript-edits.md` (687eda93a).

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
- **Dispositions.** Fixed: 14 reasons and the C12 claim now state their evidence type (ce69d9197); the bounds and the
  counting rule are explained (026197f34, section 5-6) and carried into the manuscript limitations (bc2552cc3). Open:
  the two links with no review (validation report, "Links without any review: 2") are still not traced.
- **Headline.** Weakest claims by direct evidence: C07, C09, C08, C19 and C03.
- **Working files.** `rev09-evidence-separation.md` and `.csv` (026197f34), `rev09-narrowings.md` (ce69d9197).

### REV-10: treatment fidelity, independent evaluators, controls (P1)

- **Scope.** What each RC1 entry can and cannot supply; a design for the new study's oracles, goldens, fidelity
  checks and controls.
- **Date, commit.** 2026-12-09. Note bc2552cc3; Round 8 handoff 55b47fcd7, owner decisions 1ca16744c; S-6 goldens
  a3e01b71a.
- **Findings (not graded).** Four RC1 gap classes: most outcomes are scored by product code; no negative control in
  E09, E11, E17, E31 or the paid supplement; tool use and note-level lock application not checked; every planted
  label comes from project code. Twelve study items S-1..S-12.
- **Dispositions.** RC1: disclosed in the manuscript, no entry changed (G1). Deferred to Round 8: S-1 to MG-1037,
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
  manuscript (bc2552cc3). Deferred: the gaps to candidate study CS-8 and the Round 8 oracle work.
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
  `doc-cut-decision-packet.md` (73b2cdc54).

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
  the rerun on the filled manuscript (XR-23); the 113 vs 115 narrowing count; one DOI not checkable offline.
- **Headline.** Every found problem has a fix; a rerun after the rewrite is still owed.
- **Working files.** `rev17-findings.csv`, `rev17-edits.json` (a620862bd), `rev17-leftovers.md` (1cb810f3d),
  `rev17-remaining-checks.md` (d97e22a0e), `rev17-leftover-fixes.md` (687eda93a).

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

What still blocks the X06 closeout or the 400 USD study, at 9515a2225. XR ids are the rows of
[x06-research-closeout-checklist.md](../research-review-audit/x06-research-closeout-checklist.md) (d4fd298fd).
Limitations that block nothing (for example REV-04's six raw-only numbers) are not listed.

| # | Item | Source | Blocks | Waits on | Owner |
|---|---|---|---|---|---|
| 1 | Fill all 42 entries with outcome, effective n, shrink counts and not_run reasons; run inventory with every attempt | REV-11; XR-12, XR-17 | X06 | Runs end, verified result files | Research |
| 2 | Check the REV-06 reframe at closeout and fill RC1 slots A-J | REV-06; XR-07, XR-22 | X06 | Item 1 | Research |
| 3 | Candidate-study register with RC1 cost per cell | REV-14; XR-21 | X06 | RP-031 report (XR-16) | Research |
| 4 | REV-17 rerun on the filled manuscript; the 113 vs 115 count; the DOI not checkable offline | REV-17; XR-23 | X06 | Item 2 | Research |
| 5 | Same-host Track A label: a dated, owner-approved deviation row before any reproduction output | REV-13; XR-03 | X06 (Track A) | Owner via PM | Owner, research drafts |
| 6 | Tracks A1 and B2 after the window | REV-13; XR-18, XR-19 | X06 | Item 5, custody copy | Engineering runs, research compares |
| 7 | Track C1 record gaps: MG-963 ledger cites run 185826Z, not the gate on 3190b5597 | REV-13; 32c168faf | X06 record | PM | PM |
| 8 | Owner acceptance of the narrowed literature-audit scope (counted and contrary links, not all 807 PDFs) | REV-18 item 5; XR-25 | X06 | Owner via PM | PM |
| 9 | Seven doc-cut decisions | REV-16; XR-04; packet 73b2cdc54 | X06 and the merges into this file | Owner via PM | Owner, research drafts |
| 10 | RP-031 report pins and the two open analysis rules (MG-923 "met" fields, variance-block statistic) | XR-01, XR-02 | X06 (RP-031 report) | None for XR-01; before step 9 for XR-02 | Research |
| 11 | Packaging fixes: path clean-up, W3C line for `xml.xsd`, optional Qt note | REV-15; XR-24 | Any paper package | None | Research |
| 12 | The two links with no review | REV-09 (REV-02 acceptance) | Neither; disclose if untraced at X06 | None | Research |
| 13 | Empty `neto2026.pdf` in MG-doc | REV-01 | Neither | Owner | PM to the owner |
| 14 | Independent oracles and controls: MG-1102 (S-2, S-7), MG-1103 (S-10); placements in MG-1037, 1044, 1045, 1047, 1049, 1050 | REV-10 | 400 USD study (before any outcome is scored) | Round 8 | Engineering |
| 15 | S-9 and S-11 protocol clauses (fidelity pass rules; oracle-product acceptance rule) | REV-10 | 400 USD study protocol | Item 14 designs | Research |
| 16 | Metric validity study with an independent oracle (CS-8); REV-12's 8 gaps | REV-12, REV-14 | 400 USD study endpoints | Item 14 | Research and engineering |
| 17 | Owner's 11 questions; budget choice (raise CS-1 n or fund one second study); P08 reviewer approval | REV-14 | 400 USD study registration | Owner, reviewer | Owner via PM |
| 18 | Independent-host reproduction and a byte-reproducible build (F27 notes, no MG id) | REV-13 | 400 USD study reproduction claims | Round 8 | Engineering |
| 19 | Licence items 1-4, 7, 8 (missing licence fields, MIDI Association documents, provider terms per key) | REV-15 | 400 USD study artifact release | None | Research; provider terms PM |
| 20 | Disposition of the 56 sweep works, first the partial contradiction of C05 | Literature sweep | Neither for X06; study design input | Research-lead read | Research |
