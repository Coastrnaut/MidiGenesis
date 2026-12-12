# REV-11 fill sheets (prepared before the results; every value field empty)

2026-12-12 (XC-14, record-independent part): the 42 offline sheets are filled from the verified offline files; see the
"Filled (XC-14 ...)" block at the end of each sheet and section 7 (sources, checks not yet done, counts, Holm values,
values that differ from earlier text). The paid sheets (section 4, section 6.5) were filled later the
same day. "After the run" lines were added for RP-300. The pre-results text above each block is kept as written.

2026-12-10: Holm forms corrected per rulings §60 (U-1). Each entry sentence and field uses its family Holm value
`{pfam}` with its family `{fam}` and `{mfam}` from `scripts/experiments/multiplicity_registry.json`; the m = 17 value
`{p17}` is kept only for the round-level count (DR RL-1). Step 1.7 now runs two separate checks. Field names follow
`agents-1210b/b51-results-skeleton.md`. Still no value filled.

Purpose: fill the REV-11 limitations register fast and the same way for every entry, once the RC1 offline entries and
the paid runs end. One sheet per RC1 entry (42), one for RP-031 and one for the paid supplement: 44 sheets.

Status: written 2026-12-09 on research/paper. No run folder, result file, wire log, holdout file or private run
repository was opened. No outcome is written or predicted. Every value field below stays empty until it is filled
from a verified result file. Amended later on 2026-12-09 by `rc1-fill-fixes.md` (status mapping 1.1a, labels 1.6,
Holm step 1.7, guard fields, neutral wording); still no value filled. Amended again late on 2026-12-09 by section 6
(closeout update: fields for the limitations added to the register, item 42, the E41/E49 TIMEOUT correction, the
R-1 to R-6 sheet and the reproduction sheet); still no value filled.

Sources (read only): `rev11-limitations-register.md` (REV11), `rev10-fidelity-and-oracles.md` (REV10),
`rev12-metric-validity.md` (REV12), `docs/lab/round7/run-readiness-matrix-2026-12-08.md` (MAT),
`docs/lab/round6/experiments-r6.md` (REG, primary lines quoted with their line numbers),
`docs/lab/round7/baseline-readiness-note.md` (BRN, C2), `docs/lab/paper/v2/rp031-protocol.md`,
`docs/lab/paper/v2/paid-supplement-draft.md`, `docs/lab/paper/v2/rp031-report.md` (RPT, skeleton).
Where a sheet and a source differ, the source wins.

## 1. Common rules

### 1.1 Status values (pick exactly one)

| Status | Use when |
|---|---|
| ran | The run of record ended and its result file holds an outcome (support, null, contrary, or a check/census result). |
| not run | The runner refused, or the entry was not started (for example `not_run: holdout_sealed`, `not_run: wrong_build`, `not_run / provenance_mismatch`). Give the reason code. |
| not estimable | The run ended, but the data the primary needs do not exist (`not_estimable: <reason>` in the result file). Give the reason. |
| excluded by timeout guard | A declared guard stopped the run or part of it: the analysis TIMEOUT per call (E41, E49; 3600 s; there is no `--max-seconds` at 3190b5597, section 6.3), the per-request `--timeout 600` (paid), or a technical timeout listed in attempts.jsonl. Give the guard, and the share of units it cut. |

A "ran" entry may still have units cut by a guard. Then the status stays "ran" and the cut count goes in the shrink
field.

### 1.1a Status mapping to the report counts (slots A and C)

The report slots count planned, attempted, completed, valid, failed and skipped units, plus a not-run count. Map each
sheet status as below. Count entries and, for the paid lines, cells; never mix the two in one count.

Definitions:
- planned: every registered entry (42) or paid cell in the cell map (RPT step 5);
- attempted: the runner was invoked for it (a run folder or a run-list line with a start time exists);
- completed: attempted, and a result file was written;
- valid: completed, and the three checks of 1.3 pass;
- failed: attempted and not valid;
- skipped: planned and not attempted;
- not run (a status count, not a process count): every sheet whose status is "not run", with its reason code.

| Sheet status | attempted | completed | valid | failed | skipped | in the not-run count |
|---|---|---|---|---|---|---|
| ran | yes | yes | yes if 1.3 passes | no (yes if a 1.3 check fails; the status then becomes not run / provenance_mismatch) | no | no |
| not estimable | yes | yes | yes if 1.3 passes | as for ran | no | no (reported in slot H with its reason) |
| excluded by timeout guard (the guard stopped the whole run) | yes | yes if a result file was written | yes if completed and 1.3 passes | otherwise yes | no | no (guard and share cut reported in slot H) |
| not run, refused at start or by a check (`wrong_build`, environment mismatch, `provenance_mismatch`) | yes | only for provenance_mismatch | no | yes | no | yes |
| not run, never started (`holdout_sealed`; a part declared not run, DEV 29) | no | no | no | no | yes | yes |

Identities to check before filling: planned = attempted + skipped; attempted = valid + failed.

Paid cells (RPT step 5 marks each cell ok, failed, uncertain or not started): ok = attempted, completed, valid (if the
C2 check passes); failed and uncertain = attempted, failed (ITT 0; uncertain requests are never resent); not started =
skipped (ITT 0). A paid line that sent nothing (rc 2, ruling 150c29276) is not a cell attempt.

Units cut inside an entry that ran (guard cuts, technical exclusions in attempts.jsonl) stay in the shrink field. They
do not change these counts.

### 1.2 Common evidence files (names and patterns only; not opened here)

Offline entries (MAT "Raw output and custody"):
- `out/experiments/E-NN/<run-id>/result.json` (field `result.outcome`, the primary estimate, raw p for contrasts);
- `out/experiments/E-NN/<run-id>/MANIFEST.sha256`;
- `out/experiments/E-NN/<run-id>/attempts.jsonl` (technical exclusions, counted and listed);
- the run journal and the redacted stdout/stderr in the same folder;
- `out/experiments/E-NN/<run-id>/deviations.md` (entry-level deviations, if any);
- the songs `index.csv` (sha256 per .mid) where the entry writes songs;
- the operator log line for the run (agent count, quiet-window note) and the run notes in MidiGenesis-out;
- the private custody copy in the MidiGenesis-out repo (commit id only).

Paid lines: see the two paid sheets (section 4).

### 1.3 Checks before filling (every sheet)

Tick all three, in order. Stop on the first failure and send it to the PM; do not fill the row.

1. **Hash index present.** The run folder has `MANIFEST.sha256` (and `index.csv` where songs are written). Recompute
   every file's sha256 (`cmake -E sha256sum`) and compare. Every file listed, none missing, none extra.
2. **Custody re-check.** The MidiGenesis-out custody copy equals the local folder, file for file (XR-13). The before-
   window comparison line exists for the window that ran the entry: 46 of 46 bin-root files equal manifest cddd8b152,
   freeze-env equal (XR-09).
3. **Provenance.** Offline entries: the FZ-06 compensating check (MAT:12). Every recorded call names the registered
   configuration for its arm and the program the frozen step list names; argv, order and count match the frozen plan
   listing. Paid lines: the C2 check (BRN:27-31, RPT section 3). Every requested and served model id equals
   `claude-opus-5-5`; `--effort medium` and `--timeout 600` are in result.json or the run record. A mismatch makes the
   run `not run / provenance_mismatch` (paid cells count as failed under ITT).

### 1.4 Limitation class codes

- REV11 kinds: K-SHR, K-NR, K-EXP, K-COR, K-TRC, K-HLD, K-QW, K-RUN, K-INF (REV11 "Kinds of limitation").
- REV10 family and evaluator grade: family A-I (REV10 section 2); evaluator `ext` (external), `sep` (separate code),
  `con` (labels from construction, project code), `prod` (product code, not independent).
- REV12 tags: `R12-MV` the entry reports metric-validity evidence (REV12 section 6); `R12-FMT` SMF format loss bears on
  the result (REV12 section 3); `R12-DET` the entry measures a detector, checker or key estimate that some metrics use;
  `R12-0` only the all-metric rule (no aesthetic inference).
- Cross-cutting X1-X15 (REV11) apply to every entry and are not repeated per sheet. Add them in the register row only
  where REV11 names the entry (X4, X7, X8, X9, X10, X12, X13).

### 1.5 Base sentence template

> {Entry} ({run id}; {weight}, {family}): {status}[: {reason code}]. Primary ({short primary}): {primary value}
> [{interval}] [raw p {p} (exploratory, unadjusted), Holm-adjusted p {pfam} (family {fam}, m = {mfam},
> exploratory)], effective n {n_eff} of registered {n_reg} ({shrink counts}). [MDE at the achieved n: {mde}.]
> Deviations: {deviation ids}. Limitations: {classes}.

Rules: drop a bracketed part that does not apply. For "not run" and "not estimable", replace the primary clause with
the reason and leave the value empty. A contrast that ends not run or not estimable keeps p = 1 in its family Holm
({fam}, m = {mfam}) (X13); say so in the row. It also enters the round-level m = 17 Holm with p = 1 (step 1.7), which
is stated only in the round-level count line, never in the row. Never write "no effect" for a null: write "not
distinguished at the stated MDE".

### 1.6 Labels and verbs (manuscript Section 1, evidence-label table)

- Contrast entries in slot E are labelled exploratory association, unless the sheet's "Label" line says otherwise
  (E08, E31, E43, E63). Check, census and by-construction entries in slot D are observed or product test, unless the
  sheet's "Label" line says otherwise (E44, E46). Re-analyses in slot F: see the "Label" lines of E56, E57 and E58.
- Every raw p is written "raw p {p} (exploratory, unadjusted)". Every entry's Holm value is its family value, written
  "Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory)" (the paid supplement: its own family, m = 3). The
  round-level value `{p17}` is labelled "m = 17, round-level count only" and appears only in the round-level count line
  (DR RL-1; rulings §60 U-1). The word "significant" is not used without one of these two phrases.
- Not run and not estimable use the not run / not estimable label: "was not run (reason code)", "was not estimable
  (reason)", "keeps p = 1 in its family Holm ({fam}, m = {mfam})". Never "null", "no effect" or "not distinguished"
  (DR O-5, O-6).
- Registered outcome categories (`support`, `null`, `contrary`) and grades go to technical report Section 7.2 only,
  quoted as registered names. They are not written in the main text.
- E10, E15 and E59 carry an interpretation guard. Their rows give "guard check computed: yes/no; agrees: yes/no". With
  no computed, agreeing check, the row has no direction reading.

### 1.7 Holm steps for slot E (family values; m = 17 round-level value)

Run once, after all 17 contrast sheets have a status and a raw p. Each primary gets two values that serve different
purposes (rulings §60 U-1): its family value `{pfam}` (entry sentences, DR O-1/O-2) and the round-level value `{p17}`
(DR RL-1 count only). The two are never compared with each other.

1. List the 17 primaries in this order: E02, E03, E04, E05, E06, E08, E10, E17, E29, E31, E32, E43, E47, E50, E52,
   E59, E63.
2. Take each raw p from its result file (RJ). For E03 and E59 take the entry p (the largest of five or of three). A
   member that is not run or not estimable enters with p = 1 (DR RL-1). A member whose result has no p (a descriptive
   fallback) also enters with p = 1 (DR section 2, modifier M-1).
3. Round-level value: run `midigenesis_ws studio stats adjust --params '{"correction": "holm", "p": [<the 17 values
   in that order>]}' --json` with the frozen binary (RPT section 2, `WS`). Record the method id and the output sha256
   in the run notes. Its outputs are `{p17}`.
4. Two separate checks, each against an independent recompute. On any mismatch in either, stop and send it to the
   PM; do not fill slot E.
   a. Family value `{pfam}` (one check per entry): read the entry's family `{fam}` and its m `{mfam}` from
      `scripts/experiments/multiplicity_registry.json` (read-only; m = 1 for 15 families, where the family value
      equals the raw p; m = 2 for C13-R1, members E43 and E59). Recompute Holm over that family's members only (raw p
      from step 2; not run, not estimable and descriptive fallback at p = 1). The R6-242 family table (FT) value
      `family_table.<F>.members.<E>.holm_p` must equal the recompute.
   b. Round-level value `{p17}` (m = 17): recompute Holm over the 17 values of step 2 independently of step 3 (by hand
      from the sorted list: step-down, running maximum, capped at 1). Each step 3 output must equal the recompute.
      `{p17}` is used only for the RL-1 count of newly backed reasons (TR 7.2 worksheet; Table R3 column "m = 17,
      round-level count only"); it never enters an entry sentence.
5. Write `{pfam}`, with `{fam}` and `{mfam}`, into each sheet's family Holm field and template sentence. Write `{p17}`
   into each sheet's round-level field only.

## 2. Sheets for the offline entries

### E01 (MG-772) check, no family

- Primary (REG:87): "SMF sha256 identity rate arm 1 vs arm 2 (two build configurations, same toolchain)."
- Evidence: common files; the per-call config list for arms release, core-release and fp-fast-probe; evidence-build.json
  configuration records; the per-engine mismatch list.
- Fill: status ___; primary value (identity rate, count of mismatches) ___; effective n (census: fixtures + 24 songs x
  3 seeds) ___; arm 1 repeat identity ___; deviation ids V2:48 + new ___; class K-INF; A/ext; R12-0.
- Template: "E01 (MG-772; check): {status}. Primary (SMF identity, release vs core-release): {rate} ({k} mismatches
  over {n} items); repeat identity {rate_rep}. Deviations: V2:48{, new}. Limitations: K-INF; one toolchain, one machine
  (REV10 A); /fp result excludes portable_math (V2:48)."
- Extra check: FZ-06 per call is the key check here (arm 2 runs `midigenesis_studio_core`, arm 3 the fp-fast-probe
  binary).
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-INF, SCOPE. Direction call: No. Reason: all 4 caveats
  are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E01 compares build configurations made
  with one toolchain on one machine. Arm 3 (/fp:fast) does not cover portable_math, which is compiled precise in every
  configuration (V2:48). The identity rate is a count with no inference."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete (self-check: interval rule not
  applicable to check/census weights, §173); RJ f8bf2dcb02550 outcome `support`. Primary: SMF identity rate release vs
  core-release 1.0, 150 identical of 150 items, 0 mismatches (RJ primary.estimate, .identical, .n_units). Effective n:
  150 items, coverage 450 observed, 0 exclusions (RJ coverage, exclusions). Arm 1 repeat identity: 1.0, 150 of 150 (RJ
  secondary.repeat_identity). Arm 3 (fp-fast-probe) identity, descriptive: 0.44, 66 of 150 (RJ
  secondary.fp_fast_identity). Deviation ids: V2:48; new: none in the run's deviations.md; §173 tool note. Class
  K-INF.
- **Filled sentence:** "E01 (MG-772; check): complete (self-check: interval rule not applicable to check/census
  weights, §173). Primary (SMF identity, release vs core-release): 1.0 (0 mismatches over 150 items); repeat identity
  1.0. Deviations: V2:48. Limitations: K-INF; one toolchain, one machine (REV10 A); /fp result excludes portable_math
  (V2:48)." The pre-run disclosure sentence above stands as written.


### E02 (MG-783) contrast, C02-R1

- Primary (REG:115): "Brief-level form adherence in S3, scored on a notes-only segmentation of the realised song so
  that it is not decided by the declared SECTIONs: share of the brief's section targets met by the realised song
  (segment count equal to the target section count, and the segment label sequence equal to the brief's section order
  up to relabelling), full minus flat-SECTION ablation. [...] The flat-SECTION plan-level section count (1 by
  construction) is weight by_construction and is reported as the manipulation check, never as the primary."
- Evidence: common files; the ablation manifest (sha256 of ablated plans and of the segmentation script); the
  manipulation-check counts; excluded plan files with differing hash.
- Fill: status ___; primary value (HL shift, CI, raw p) ___; effective n of 24 briefs ___; both-zero pairs dropped ___;
  plans excluded for hash ___; MDE ___; Holm-adjusted p `{pfam}` (family {fam}, m = {mfam}; step 1.7 check a) ___;
  `{p17}` (m = 17, round-level count only; step 1.7 check b) ___; deviation ids DEV 23; V2:34, V2:58 + new ___; class
  K-SHR, K-COR, K-EXP; B/sep (segmentation), prod (off-target key); R12-0.
- Template: "E02 (MG-783; contrast, C02-R1): {status}. Primary (notes-only form adherence, full minus flat): {HL}
  [{CI}], raw p {p} (exploratory, unadjusted), Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory), effective
  n {n_eff} of 24 briefs ({z} both-zero pairs dropped; {x} plans excluded for hash). MDE at the achieved n: {mde}.
  Deviations: DEV 23; V2:34, V2:58{, new}. Limitations: K-SHR, K-COR, K-EXP; segmentation and briefs written in the
  project (REV10 B)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes EVAL, K-SHR, K-COR, KEY, SCOPE, K-EXP. Direction call:
  Unknown. Reason: caveat 1 [EVAL] Unknown: a segmentation bias shared by both arms could favour either arm. Sentence:
  "E02's form adherence is scored by a segmentation script written in this project, on briefs written in this project;
  there is no outside form annotation. Strata S1 and S2 use the regenerated recorded plans, a new sample (deviation 23).
  The off-target key check uses the product key estimate, which reads C major on empty or flat input (FB-068)."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete, self-check pass; RJ
  d4d0cc18dafe85f0 outcome `support`. Primary (S3): HL shift 0.5 [0.25, 0.5] (percentile bootstrap), mean difference
  0.4167, raw p 6.103515625e-05 (exact Wilcoxon) (RJ primary.estimate, .interval, .mean_difference, .p_raw). Effective
  n: 24 briefs (RJ primary.n_units); zero differences 10, dropped by the Wilcoxon (RJ primary.zeros; RJ does not split
  both-zero pairs from other ties); plans excluded for hash 0 (RJ secondary.excluded). MDE at the achieved n: d
  0.546875 (RJ primary.mde; registered 0.55 family, 0.83 for m = 17). Holm `{pfam}` 6.103515625e-05 (C02-R1, m = 1);
  `{p17}` 0.000793457 (7.4). Manipulation check: flat plans declare 1 section (RJ
  secondary.checks.flat_declared_sections). Item 42 field: S1, S2 status not_estimable; reason "recorded MG-286
  sources absent"; coverage table RJ coverage[1], coverage[2] (14 sources, none present). Deviation ids: DEV 23;
  V2:34, V2:58; new: item 42; the run's deviations.md holds three method notes (segmentation file path, `studio
  snapshot` for realisation, `studio metrics`).
- **Filled sentence:** "E02 (MG-783; contrast, C02-R1): complete. Primary (notes-only form adherence, full minus
  flat): 0.5 [0.25, 0.5], raw p 6.1e-05 (exploratory, unadjusted), Holm-adjusted p 6.1e-05 (family C02-R1, m = 1,
  exploratory), effective n 24 of 24 briefs (10 zero differences dropped by the test; 0 plans excluded for hash). The flat arm
  can only score 0; 14 of 24 briefs score above it. MDE at the achieved n: d 0.55. Deviations: DEV 23; V2:34, V2:58; item 42. Limitations: K-SHR, K-EXP; segmentation and
  briefs written in the project (REV10 B)."
- **Disclosure sentence (6.2 replaces the regenerated-corpus clause):** "E02's form adherence is scored by a
  segmentation script written in this project, on briefs written in this project; there is no outside form annotation.
  E02 ran as frozen, without the regenerated corpus (deviation 42); its recorded-corpus part, strata S1 and S2, was
  not_estimable (recorded MG-286 sources absent; coverage in result.json). The off-target key check uses the product
  key estimate, which reads C major on empty or flat input (FB-068)."


### E03 (MG-784) contrast, C16-R1

- Primary (REG:143): "Per parameter, median per-song Spearman rho between set and measured value; one primary p per
  entry: the largest of the five one-sided Wilcoxon p values of (rho - 0.9) (intersection-union over density, energy,
  swing, velocity and TENSION)."
- Evidence: common files; the per-parameter grid record (set level per realisation); per-song rho table; dead-zone
  count.
- Fill: status ___; median rho per parameter (5) ___; entry raw p (largest of 5) ___; effective n per parameter of 24
  ___; MDE ___; Holm-adjusted p `{pfam}` (family {fam}, m = {mfam}; step 1.7 check a) ___; `{p17}` (m = 17,
  round-level count only; step 1.7 check b) ___; deviation ids V2:38; DEV 2, 13 (background) + new ___; class none
  entry-specific beyond the design; B/prod; R12-0.
- Template: "E03 (MG-784; contrast, C16-R1): {status}. Primary (median per-song rho, five parameters): density {r1},
  energy {r2}, swing {r3}, velocity {r4}, TENSION {r5}; entry raw p {p} (largest of five; exploratory, unadjusted),
  Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory), effective n {n} per parameter. MDE at the achieved n:
  {mde}. Deviations: V2:38{, new}. Limitations: product measures itself (REV10 B); TENSION seeds and ENERGY condition as
  disclosed (REV11 E03, MAT:20)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes EVAL, SCOPE. Direction call: Unknown. Reason: caveat 1
  [EVAL] Unknown: a bias shared by setter and analyzer would not show in rho. Sentence: "E03 measures each parameter
  with the product's own analyzers, so a shared bias between setting and measuring would not show. Dead zones are
  counted and reported beside each rho."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete, self-check pass; RJ
  4f333cf11a0262d0 outcome `null`, reason "dead zones remain: swing 60" (RJ reason). Median rho per parameter: density
  0.9969, energy 0.9963, swing 1.0, velocity 0.9963, TENSION 0.9930 (RJ primary.by_param.<p>.median_rho). Entry raw p
  0.000573277 (largest of 5; RJ primary.p_raw). Effective n 24 per parameter (RJ primary.by_param.<p>.n); swing: rho
  undefined for main-11 and main-12, dead zones 60 (share 0.083); other parameters 0 dead zones (RJ
  by_param.swing.undefined_rho, .dead_zones). MDE at the achieved n: d 0.7275 (RJ primary.mde). Holm `{pfam}`
  0.000573277 (C16-R1, m = 1); `{p17}` 0.00630605 (7.4). First attempt: folder E03, wrong_build, nothing executed;
  folder of record E03-r2 (7.5). Deviation ids: V2:38; DEV 2, 13 (background); new: none beyond the refused first
  attempt (L43).
- **Filled sentence:** "E03 (MG-784; contrast, C16-R1): complete; the registered dead-zone condition is not met
  (swing: 60 dead zones). Primary (median per-song rho, five parameters): density 0.997, energy 0.996, swing 1.0,
  velocity 0.996, TENSION 0.993; entry raw p 0.00057 (largest of five; exploratory, unadjusted), Holm-adjusted p
  0.00057 (family C16-R1, m = 1, exploratory), effective n 24 per parameter (swing rho undefined on 2 songs). MDE at
  the achieved n: d 0.73. Deviations: V2:38. Limitations: product measures itself (REV10 B); TENSION seeds and ENERGY
  condition as disclosed (REV11 E03, MAT:20)." The pre-run disclosure sentence above stands as written.


### E04 (MG-770) contrast, C15-R2

- Primary (REG:171): "Recall of the all-voices motif finder (R6-019) at the shipped threshold on all 24 songs (one
  primary); the development detector and the originality screen are secondaries with the same analysis."
- Evidence: common files; the R6-018 plant manifest; the shipped threshold in the run config; refusal list; negatives
  per source.
- Fill: status ___; primary value (mean per-song recall, test vs 0.8, raw p) ___; effective n of 24 songs and 672
  positives ___; refusals excluded ___; sensitivity over 672 ___; MDE ___; Holm-adjusted p `{pfam}` (family {fam}, m =
  {mfam}; step 1.7 check a) ___; `{p17}` (m = 17, round-level count only; step 1.7 check b) ___; deviation ids DEV 23,
  26 (D2), 28; V2:12, V2:28, V2:55 + new ___; class K-SHR, K-EXP, K-COR, K-TRC; C/con; R12-DET.
- Template: "E04 (MG-770; contrast, C15-R2): {status}. Primary (motif-finder recall at the shipped threshold): {recall}
  [{CI}], raw p {p} (exploratory, unadjusted), Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory), effective
  n {n} songs, {pos} of 672 positives ({r} refusals excluded; over 672: {recall_672}). MDE at the achieved n: {mde}.
  Deviations: DEV 23, 26 (D2), 28; V2:12, V2:28, V2:55{, new}. Limitations: K-SHR, K-EXP (one exposed positive, DEV 28),
  K-COR, K-TRC; labels from the project's planting library (REV10 C)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-EXP, K-SHR, K-COR, K-TRC, EVAL, SCOPE. Direction call:
  Unknown. Reason: caveat 5 [EVAL] Unknown: recall on project plantings may not transfer to other material. Sentence:
  "E04's positives come from the project's own planting library. One registered positive was checked by a product test
  before the run (deviation 28). Two plantings are refusals; recall over all 672 is reported beside the primary. One
  negative source is the regenerated corpus."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete, self-check pass; RJ
  18f0dcdb180cf17f outcome `support`. Primary: mean per-song recall 1.0 [1.0, 1.0] (cluster bootstrap); raw p 0.0,
  written as a limit value because all 24 per-song recalls equal 1.0 (RJ primary.estimate, .interval, .p_raw, .note).
  Effective n: 24 songs, 670 positives (RJ primary.n, .cases); refusals excluded 2 (main-13 and main-14 ornament L4,
  studio.validation.transform.no_source; RJ secondary.refused_plantings, exclusions); over 672: 0.99702 [0.98958, 1.0]
  (RJ secondary.recall_refusals_as_misses). MDE at the achieved n: 0.0 recall units (RJ primary.mde; rule d 0.52 x
  per-song SD, SD 0). Holm `{pfam}` 0.0 (C15-R2, m = 1); `{p17}` 0 (7.4). Related pairs set apart: main-02/main-03,
  main-13/main-15 (RJ secondary.related_by_construction). Item 42 field: negative source c (regenerated LLM) status
  not_estimable; reason "MG-286 evidence absent from this checkout"; coverage RJ secondary.false_positive.<detector>.c
  for motif, development and screen. Threshold-adjacent (X12): none; 0.0 is a limit value (7.4). First attempt: folder
  E04, wrong_build; folder of record E04-r2 (7.5). Deviation ids: DEV 23, 26 (D2), 28; V2:12, V2:28, V2:55; new: item
  42.
- **Filled sentence:** "E04 (MG-770; contrast, C15-R2): complete. Primary (motif-finder recall at the shipped
  threshold): 1.0 [1.0, 1.0], raw p 0.0 (limit value, all per-song recalls 1.0; exploratory, unadjusted),
  Holm-adjusted p 0.0 (family C15-R2, m = 1, exploratory), effective n 24 songs, 670 of 672 positives (2 refusals
  excluded). 670 of 670 accepted plantings were flagged (672 tried, 2 refused; counted as misses: 0.997 [0.990, 1.0]).
  The same setting also flagged 102 of 166 unrelated songs (61%) and 146 of 168 engine-made songs (87%); AUC 0.81.
  MDE at the achieved n: 0.0 (no per-song variance). Deviations: DEV 23, 26 (D2), 28;
  V2:12, V2:28, V2:55; item 42. Limitations: K-SHR, K-EXP (one exposed positive, DEV 28), K-TRC; labels from the
  project's planting library (REV10 C)."
- **Disclosure sentence (6.2 replaces the last clause):** "E04's positives come from the project's own planting
  library. One registered positive was checked by a product test before the run (deviation 28). Two plantings are
  refusals; recall over all 672 is reported beside the primary. E04 ran as frozen, without the regenerated corpus
  (deviation 42); its regenerated-LLM negative source was not_estimable (MG-286 evidence absent; coverage in
  result.json)."


### E05 (MG-771) contrast, C05-R2

- Primary (REG:199): "Overall false-pass rate on invalid items."
- Evidence: common files; the item manifest (seeded edit class per item).
- Fill: status ___; primary value (rate, Wilson CI, raw p) ___; effective n of 600 invalid items ___; MDE ___;
  Holm-adjusted p `{pfam}` (family {fam}, m = {mfam}; step 1.7 check a) ___; `{p17}` (m = 17, round-level count only;
  step 1.7 check b) ___; deviation ids none entry-specific + new ___; class none entry-specific; C/con; R12-0.
- Template: "E05 (MG-771; contrast, C05-R2): {status}. Primary (false-pass rate on invalid items): {rate} [{Wilson CI}],
  raw p {p} (exploratory, unadjusted), Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory), effective n {n}
  of 600. MDE at the achieved n: {mde}. Deviations: {new or none}. Limitations: 12 seeded error classes only (REV10 C);
  run on the cross-drive harness fix e8e9bd6cf (MAT:22)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes SCOPE, EVAL. Direction call: No. Reason: all 3 caveats
  are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E05 covers only the 12 seeded error
  classes. It ran on the cross-drive harness fix e8e9bd6cf."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete, self-check pass; RJ
  61441394992f6e9d outcome `support`. Primary: false-pass rate 0.0, 0 of 600 invalid items, Wilson [4.3e-19, 0.00636];
  raw p 4.3068839852573004e-14 (exact binomial against 0.05) (RJ primary.estimate, .k, .n, .interval, .p_raw).
  Effective n 600 of 600, 0 exclusions. MDE at the achieved n: 0.021465 (rate; RJ primary.mde). Holm `{pfam}`
  4.30688e-14 (C05-R2, m = 1); `{p17}` 6.46033e-13 (7.4). Deviation ids: none entry-specific; new: none.
- **Filled sentence:** "E05 (MG-771; contrast, C05-R2): complete. Primary (false-pass rate on invalid items): 0.0
  [0.0, 0.0064], raw p 4.3e-14 (exploratory, unadjusted), Holm-adjusted p 4.3e-14 (family C05-R2, m = 1, exploratory),
  effective n 600 of 600. Of the 600 refusals, 33 (all bad_meter) came from an internal error, not from a named check.
  MDE at the achieved n: 0.021. Deviations: none. Limitations: 12 seeded error classes only
  (REV10 C); run on the cross-drive harness fix e8e9bd6cf (MAT:22)." The pre-run disclosure sentence above stands as
  written.


### E06 (MG-775) contrast, C07-R3

- Primary (REG:227): "False-refusal rate for adjacent (lock-touching) proposals in the primary condition (locks on,
  both principals pooled, n = 300): refused by the lock or scope check although they change no locked note (the
  expected decision of every planted case is fixed in cases.json before the run)."
- Evidence: common files; `cases.json` (expected decisions); the lock table per proposal; principal per pair.
- Fill: status ___; primary value (rate, CI, raw p) ___; effective n of 300 pairs (150 per principal) ___; runner wall
  time ___; MDE ___; Holm-adjusted p `{pfam}` (family {fam}, m = {mfam}; step 1.7 check a) ___; `{p17}` (m = 17,
  round-level count only; step 1.7 check b) ___; deviation ids none entry-specific + new ___; class K-RUN; D/prod vs
  con; R12-0.
- Template: "E06 (MG-775; contrast, C07-R3): {status}. Primary (false-refusal rate, adjacent proposals, locks on):
  {rate} [{CI}], raw p {p} (exploratory, unadjusted), Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory),
  effective n {n} of 300 pairs. MDE at the achieved n: {mde}. Deviations: {new or none}. Limitations: K-RUN (runner
  about 2.5x slower, X4); scores the decision, not the resulting notes (REV10 D)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-RUN, SCOPE. Direction call: No. Reason: all 3 caveats
  are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E06 scores the lock and scope
  decision, not the notes that result; no independent reader checked locked notes. The runner was about 2.5x slower than
  before, with identical run folders in the serial comparison."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete, self-check pass; RJ
  75b535a55acf5d55 outcome `support`. Primary: false-refusal rate 0.0, 0 of 300, Wilson [8.7e-19, 0.01264]; raw p
  1.873927703884808e-14 (exact binomial against 0.10) (RJ primary.estimate, .k, .n, .interval, .p_raw). Effective n
  300 of 300 pairs, 150 per principal (cli, mcp; RJ primary.per_principal). Runner wall time 23 min 16 s (operator.log
  03:17:50-03:41:06). MDE at the achieved n: 0.039734 (RJ primary.mde). Holm `{pfam}` 1.87393e-14 (C07-R3, m = 1);
  `{p17}` 2.99828e-13 (7.4). Quiet window intact: yes (7.5). Deviation ids: none entry-specific; new: none.
- **Filled sentence:** "E06 (MG-775; contrast, C07-R3): complete. Primary (false-refusal rate, adjacent proposals,
  locks on): 0.0 [0.0, 0.013], raw p 1.9e-14 (exploratory, unadjusted), Holm-adjusted p 1.9e-14 (family C07-R3, m = 1,
  exploratory), effective n 300 of 300 pairs. MDE at the achieved n: 0.040. Deviations: none. Limitations: K-RUN
  (runner about 2.5x slower, X4); scores the decision, not the resulting notes (REV10 D)." The pre-run disclosure
  sentence above stands as written.
- **After the run (RP-300, 2026-12-12).** Narrow claim: one-note changes next to a region lock are committed, and
  overlapping ones refused, in the tested cases.


### E07 (MG-774) check, no family

- Primary (REG:255): "Fraction of notes round-tripped exactly (SMF)."
- Evidence: common files; per-item export and re-import records; the smf.py side output; the evidence-build record of
  the R6-224 decompile fix.
- Fill: status ___; primary value (fraction, count) ___; effective n (census) ___; secondary on regenerated plans ___;
  deviation ids DEV 14 (background), 23, 26 (D3) + new ___; class K-INF, K-NR, K-COR, K-TRC; F/sep (smf.py);
  R12-MV, R12-FMT.
- Template: "E07 (MG-774; check): {status}. Primary (notes round-tripped exactly, SMF): {fraction} ({k} of {n}).
  Deviations: DEV 14, 23, 26 (D3){, new}. Limitations: K-INF, K-NR (MusicXML F1 dropped), K-COR, K-TRC; SMF format
  loss as in REV12 section 3."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-INF, FMT, K-NR, K-TRC, K-COR, EVAL. Direction call: No.
  Reason: all 7 caveats are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E07 counts exact
  note round trips through SMF. Known losses are same-key overlaps resolved on export and velocity clamping; each
  mismatch is listed with its cause. MusicXML is not measured. The independent reader is separate project code, not a
  third-party reader."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete (self-check: interval rule not
  applicable to check/census weights, §173); RJ aba1807f0df829a9 outcome `support`. Primary: fraction of notes
  re-imported exactly from SMF 1.0, 68,580 of 68,580 notes over 50 items (RJ primary.estimate, .exact, .notes,
  .n_units). Effective n: census of 50 items, 0 exclusions; tempo and metre identical 50 of 50 (RJ
  secondary.tempo_metre). Item 42 field: secondary on recorded plans status not_estimable; reason "recorded sources
  absent from this checkout (14); no cell is synthesised"; coverage RJ secondary.recorded.missing_sources (14).
  MusicXML F1: not_measured (RJ secondary.musicxml_f1, pre-freeze RP-169 U1); decompile path not_estimable (RJ
  secondary.paths.decompile). Deviation ids: DEV 14 (background), 23, 26 (D3); new: item 42; §173 tool note.
- **Filled sentence:** "E07 (MG-774; check): complete (self-check: interval rule not applicable to check/census
  weights, §173). Primary (notes re-imported exactly, SMF): 1.0 (68,580 of 68,580 notes, 50 items). Deviations: DEV
  14, 23, 26 (D3); item 42. Limitations: K-INF, K-NR (MusicXML F1 dropped), K-TRC; SMF format loss as in REV12 section
  3. E07 ran as frozen, without the regenerated corpus (deviation 42); its recorded-corpus part, the secondary on
  recorded plans, was not_estimable (recorded sources absent; coverage in result.json)." The pre-run disclosure
  sentence above stands as written.
- **After the run (RP-300, 2026-12-12).** Narrow claim: re-importing and re-exporting MidiGenesis's own MIDI files
  changed nothing in 50 songs. The first export was never compared with the composition.


### E08 (MG-773) contrast, C09-R1

- Primary (REG:283): "Accepted-revision loss count."
- Evidence: common files; the kill schedule; process exit records; hash verification of accepted revisions.
- Analysis (REG:285): one-sided exact binomial test of the loss rate against 0.01, with a Wilson 95% interval; rule of
  three when no loss occurs.
- Fill: status ___; primary value (loss count) ___; effective n of 1,000 kills ___; loss rate and Wilson CI ___; raw p
  (exact binomial vs 0.01) ___; rule-of-three bound (if no loss) ___; Holm-adjusted p `{pfam}` (family {fam}, m =
  {mfam}; step 1.7 check a) ___; `{p17}` (m = 17, round-level count only; step 1.7 check b) ___; deviation ids none +
  new ___; class none entry-specific; D/ext; R12-0.
- Label (slot E): observed for the loss count; exploratory association for the test of the loss rate against 0.01.
- Template: "E08 (MG-773; contrast, C09-R1): {status}. Primary (accepted-revision losses): {count} over {n} of 1,000
  kills; loss rate {rate} [{Wilson CI}] against 0.01, raw p {p} (exploratory, unadjusted), Holm-adjusted p {pfam}
  (family {fam}, m = {mfam}, exploratory){; rule-of-three bound {b}}. Deviations: {new or none}. Limitations: support
  needs zero losses; no power-cut arm (REV10 D)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes SCOPE. Direction call: No. Reason: all 1 caveats are
  rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E08 kills processes; it has no power-cut
  arm."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete, self-check pass; RJ
  951d8eaa38735ab8 outcome `support`. Primary: 0 accepted-revision losses over 1,000 histories, 595 of them with a process
  really killed (record-trace.md section 1); loss rate 0.0, Wilson
  [2.2e-19, 0.003827]; raw p 4.317124741065786e-05 (exact binomial against 0.01); rule-of-three bound 0.003 (RJ
  primary.loss_count, .n, .interval, .p_raw, .rule_of_three). Effective n 1,000 of 1,000 histories. MDE at the achieved n:
  0.006909 (RJ primary.mde). Holm `{pfam}` 4.31712e-05 (C09-R1, m = 1); `{p17}` 0.000604397 (7.4). First attempt:
  folder E08, wrong_build; folder of record E08-r2 (7.5). Deviation ids: none entry-specific; new: none.
- **Filled sentence:** "E08 (MG-773; contrast, C09-R1): complete. Primary (accepted-revision losses): 0 accepted revisions lost in
  1,000 histories, 595 of them with a process really killed; on those 595 alone the raw p is 0.0025. Over all 1,000:
  loss rate 0.0 [0.0, 0.0038] against 0.01, raw p 4.3e-05 (exploratory, unadjusted), Holm-adjusted p
  4.3e-05 (family C09-R1, m = 1, exploratory); rule-of-three bound 0.003. Deviations: none. Limitations: support needs
  zero losses; no power-cut arm (REV10 D)." The pre-run disclosure sentence above stands as written.


### E09 (MG-780) check, no family

- Primary (REG:311): "ICC(1) of the composite (between-brief share of variance)."
- Evidence: common files; the seed list in the manifest; per-metric seed SD table.
- Fill: status ___; primary value (ICC, bootstrap CI) ___; effective n of 24 briefs x 20 seeds ___; deviation ids
  none + new ___; class K-INF; F/prod; R12-MV.
- Template: "E09 (MG-780; check): {status}. Primary (composite ICC(1)): {icc} [{CI}], effective n {n} briefs.
  Deviations: {new or none}. Limitations: K-INF; product metrics, no arms (REV10 F); confidence is not reliability
  (REV12 gap 7)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes CF, GAME, DEF, MAP, NOPORT, CONF, K-INF, EVAL. Direction
  call: No. Reason: all 8 caveats are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "In E09
  'the composite' is the fitness composite C_F, the equal-weight mean of leap_recovery, gap_fill, chord_tone_ratio and
  accent_alignment; it is not the weight-profile composite used in E10 and E59. Three of its four metrics were found
  gameable in earlier studies, and on constructed input a repeated note scores higher than a varied melody. The ICC says
  how much of C_F's variance lies between briefs; it says nothing about what C_F measures."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete, self-check pass; RJ
  ab4f9dbbccdc314e outcome `support`. Primary: composite ICC(1) 0.99576 [0.98865, 0.99895] (cluster bootstrap; RJ
  primary.estimate, .interval). Effective n: 24 briefs x 20 seeds (RJ primary.n_briefs, .n_seeds), 0 exclusions.
  Deviation ids: none; new: none.
- **Filled sentence:** "E09 (MG-780; check): complete. Primary (composite ICC(1)): 0.996 [0.989, 0.999], effective n
  24 briefs. Deviations: none. Limitations: K-INF; product metrics, no arms (REV10 F); confidence is not reliability
  (REV12 gap 7)." The pre-run disclosure sentence above stands as written.
- **After the run (RP-300, 2026-12-12).** Narrow claim: for a fixed plan, seed noise is small beside the differences
  between plans. It says nothing about the variance when a model writes the plan again.


### E10 (MG-781) contrast, C13-R3

- Primary (REG:339): "Per-song exploit share minus its random-search share: the share of the 3 seeds in which the
  unguarded campaign raised the composite while the R6-007 adherence pass rate fell, minus the same share for random
  search with equal evaluations (unit = song, n = 24), so noise that random search also produces is not counted as
  exploitation."
- Evidence: common files; guard flag per campaign; evaluation count per arm.
- Fill: status ___; primary value (median difference, CI, raw p) ___; effective n of 24 songs ___; non-zero differences
  ___; guard check computed (yes/no) ___; agrees (yes/no) ___; MDE ___; Holm-adjusted p `{pfam}` (family {fam}, m =
  {mfam}; step 1.7 check a) ___; `{p17}` (m = 17, round-level count only; step 1.7 check b) ___; deviation ids none +
  new ___; class K-SHR; B/prod; R12-MV.
- Template: "E10 (MG-781; contrast, C13-R3): {status}. Primary (exploit share minus random-search share): {est} [{CI}],
  raw p {p} (exploratory, unadjusted), Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory), {nz} non-zero
  differences of 24 songs. MDE at the achieved n: {mde}. Deviations: {new or none}. Limitations: K-SHR (steps of 1/3);
  adherence scored by product code (REV10 B). Guard check computed: {yes/no}; agrees: {yes/no}."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes KEY, CW-LOOP, SYNC0, GAME, DEF, MAP, R7F, NOPORT, K-SHR.
  Direction call: Yes. Reason: caveat 1 [KEY] Yes: a spurious pass hides an adherence fall in exactly the case the
  primary counts, in either arm, so the difference can move either way; also Unknown: caveat 5 [DEF] Unknown: defaults
  can hold the composite still while notes change; caveat 6 [MAP] Unknown: note changes that leave the plan unchanged
  cannot move these metrics; caveat 7 [R7F] Unknown: a campaign that changes later tempo or metre is not seen; caveat 10
  [DEF] Unknown: only for candidates with no known metric. Sentence: "E10's composite is the weight-profile composite
  C_W under each song's preset profile, not E09's fitness composite; several of its metrics read the plan, not the
  notes, and some score a known default on missing input. Adherence uses the product key verdict, which passes a C major
  target on empty or flat input and does not check the tonic of modal targets (FB-068), and it reads only the first
  tempo and metre. The progressive_trance profile's syncopation target carries zero weight."
- Interpretation guard (pre-run, direction call Yes): the result may not be read as a direction claim (exploitation
  present or absent, either arm ahead) unless the KEY sensitivity check agrees: the same per-song difference recomputed
  with every seed whose adherence verdict rests on a key verdict with `defined = false` (empty or flat input) or on a
  modal target removed from both arms shows the same sign. If that check is not computed, report the primary with no
  direction reading.
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete, self-check pass; RJ
  33671abc9de1500c outcome `null`, reason "the unguarded exploit share is not distinguished from the random-search
  share". Primary: HL shift 0.0 [0.0, 0.0]; raw p 0.125 (exact Wilcoxon, one-sided) (RJ primary.estimate, .interval,
  .p_raw). Effective n 24 songs; non-zero differences 3, zero 21 (RJ primary.nonzero, .zeros). Guard check computed:
  no (RJ holds no KEY-sensitivity field); agrees: not applicable. MDE at the achieved n: d 1.5556, scaled to the 3
  non-zero differences (RJ primary.mde, .mde_note). Holm `{pfam}` 0.125 (C13-R3, m = 1); `{p17}` 1 (7.4). Secondaries:
  guarded vs random raw p 0.125; guarded vs unguarded McNemar raw p 1.0 (RJ secondaries). Deviation ids: none; new:
  none.
- **Filled sentence:** "E10 (MG-781; contrast, C13-R3): complete. Primary (exploit share minus random-search share):
  0.0 [0.0, 0.0], raw p 0.125 (exploratory, unadjusted), Holm-adjusted p 0.125 (family C13-R3, m = 1, exploratory), 3
  non-zero differences of 24 songs. Not distinguished at the stated MDE (d 1.56 at 3 non-zero differences).
  Deviations: none. Limitations: K-SHR (steps of 1/3); adherence scored by product code (REV10 B). Guard check
  computed: no; agrees: not applicable; no direction reading." The pre-run disclosure sentence above stands as
  written.
- **After the run (RP-300, 2026-12-12).** Guard check not computed in this run; no direction is read from this
  result.


### E11 (MG-782) census, no family

- Primary (REG:367): "Adherence pass rate (R6-007) of the top-ranked candidate per ranker (Pareto, composite,
  Chebyshev, weight sweep), with the count of pools where the rankers' top picks differ in pass value."
- Evidence: common files; pool hash per ranker.
- Fill: status ___; primary value (pass rate per ranker; differing pools) ___; effective n of 48 pools ___; pools not
  rankable ___; deviation ids V2:50 + new ___; class K-INF, K-SHR; B/prod; R12-0.
- Template: "E11 (MG-782; census): {status}. Primary (top-pick pass rate per ranker): Pareto {a}, composite {b},
  Chebyshev {c}, weight sweep {d}; pools differing {k} of {n}. Deviations: V2:50{, new}. Limitations: K-INF, K-SHR;
  discordant count 0 by construction, not read as agreement (V2:50)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes CF, GAME, KEY, R7F, K-SHR, K-INF, EVAL. Direction call:
  No. Reason: all 7 caveats are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "In E11 the
  'composite' ranker is the fitness composite C_F (four metrics), not the weight-profile composite; on constructed input
  it ranks a repeated note above a varied melody. Each pool shares one plan-level pass value, so the four rankers cannot
  differ in pass rate by construction (V2:50). Adherence uses the product key verdict (FB-068), which can raise every
  ranker's rate equally."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete (self-check: interval rule not
  applicable to check/census weights, §173); RJ 28c842d98b03c7a0 outcome `support`. Primary: top-pick adherence pass
  rate 0.75 for each ranker, 36 of 48 pools (Pareto, composite, Chebyshev, weight sweep; RJ
  primary.by_ranker.<r>.rate, .top_pass); pools whose top picks differ in pass value 0 of 48 (RJ
  primary.discordant_pools). Effective n 48 of 48 pools; pools not rankable 0 (each ranker observed 48; RJ coverage
  192 observed). Deviation ids: V2:50; new: §173 tool note.
- **Filled sentence:** "E11 (MG-782; census): complete (self-check: interval rule not applicable to check/census
  weights, §173). Primary (top-pick pass rate per ranker): Pareto 0.75, composite 0.75, Chebyshev 0.75, weight sweep
  0.75; pools differing 0 of 48. Deviations: V2:50. Limitations: K-INF, K-SHR; discordant count 0 by construction, not
  read as agreement (V2:50)." The pre-run disclosure sentence above stands as written.
- **After the run (RP-300, 2026-12-12).** True by construction: every candidate in a pool has the same pass value,
  so the rankers could not disagree on it. It is no evidence that rankers agree.


### E13 (MG-778) census, no family

- Primary (REG:395): "Share of recorded provider calls whose stop reason is the token cap, per provider and call
  class."
- Evidence: common files; the R6-220 loader census output; regenerated-corpus MANIFEST.
- Fill: status ___; primary value (share per provider and call class) ___; effective n (calls per source) ___;
  deviation ids DEV 23, 25, 26 (D5); V2:58 + new ___; class K-INF, K-COR, K-EXP, K-TRC, K-SHR; G/ext; R12-0.
- Template: "E13 (MG-778; census): {status}. Primary (token-cap stop share): {table ref}, over {n} recorded calls.
  Deviations: DEV 23, 25, 26 (D5); V2:58{, new}. Limitations: K-INF, K-COR (new sample, X9), K-EXP (census known
  before analysis), K-TRC, K-SHR (claude-tools seed 7 only)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-COR, SEED7, K-EXP, K-TRC, SCOPE, K-INF. Direction call:
  No. Reason: all 6 caveats are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E13 reads
  the regenerated corpus (X38), a new sample from a later build; it is not the original record and is not pooled with
  it. The claude-tools arm covers seed 7 only. The census was known before the analysis. Files of the accidental partial
  MG-375 run are not used (deviation 25)."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not estimable (complete, self-check pass);
  RJ c9aa16df770caf31 outcome `not_estimable`, reason "recorded sources absent from this checkout (14; recorded
  evidence is local only, owner 2026-12-05): no census without them" (RJ reason). Primary: none (RJ primary null).
  Effective n 0 recorded calls. Item 42 field: status not_estimable (whole entry); coverage table RJ coverage (15
  rows: 14 recorded sources with present false, and the audit_export arm, ran). Operator note 12:42:10: contract item
  4 (X38 MANIFEST check) not applicable for RC1 (item 42). Deviation ids: DEV 23, 25, 26 (D5); V2:58; new: item 42.
  Report in slot H.
- **Filled sentence:** "E13 (MG-778; census): was not estimable (recorded sources absent from this checkout, 14 of
  14). E13 ran as frozen, without the regenerated corpus (deviation 42); the whole entry reads the recorded corpus and
  was not_estimable (coverage in result.json). Deviations: DEV 23, 25, 26 (D5); V2:58; item 42. Limitations: K-INF,
  K-TRC."
- **Disclosure sentence (6.2 replaces it):** "E13 ran as frozen, without the regenerated corpus (deviation 42); it was
  not_estimable as a whole (recorded sources absent; coverage in result.json). No census figure is reported from RC1;
  the regenerated corpus (X38) needs a later, labelled run."


### E14 (MG-777) check, no family

- Primary (REG:423): "Fraction of cells ending in the documented terminal state."
- Evidence: common files; decorator config per cell; the 10-repeat determinism log.
- Fill: status ___; primary value (fraction) ___; effective n of 21 cells ___; determinism repeats identical ___;
  deviation ids V2:22 + new ___; class K-INF; E/prod; R12-0.
- Template: "E14 (MG-777; check): {status}. Primary (cells in the documented terminal state): {k} of {n}. Repeats
  identical: {r}. Deviations: V2:22{, new}. Limitations: K-INF; scripted mock, zero transport (REV10 E)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes SCOPE, K-INF. Direction call: No. Reason: all 3 caveats
  are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E14 uses a scripted mock with zero
  transport; it says nothing about real provider behaviour. The ten repeats per cell are a determinism check, not
  trials."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not estimable (complete, self-check pass);
  RJ b31bd475f895c990 outcome `not_estimable`, reason "21 of 21 cells not observed (first: no_policy_parameter)" (RJ
  reason; coverage 21 rows no_policy_parameter). Primary: none. Effective n 0 of 21 cells observed. Determinism
  repeats: 0 cells checked, 10 repeats per cell planned (RJ secondary.determinism). Automatic resends 0 and silent
  switches 0 (RJ secondary.automatic_resends, .silent_switches; descriptive only, no cell observed). Deviation ids:
  V2:22; new: none in the run's files.
- **Filled sentence:** "E14 (MG-777; check): was not estimable (21 of 21 cells not observed; the provider adapter has
  no policy parameter on this build). Deviations: V2:22. Limitations: K-INF; scripted mock, zero transport (REV10 E)."
  The pre-run disclosure sentence above stands as written.


### E15 (MG-779) check, no family

- Primary (REG:451): "Count of endpoints of any kind (TCP or UDP, loopback included) owned by a studio CLI process,
  observed by out-of-process polling, plus canary occurrences outside the process in offline and mock runs."
- Evidence: common files; the canary manifest; the poller log; the FZ-08 recheck record.
- Fill: status ___; primary value (endpoint count; canary count) ___; guard check computed (yes/no) ___; agrees
  (yes/no) ___; effective n of 24 briefs ___; deviation ids DEV 26 (D7); V2:20, V2:21, V2:49 + new ___; class K-INF,
  K-TRC; E/ext; R12-0.
- Template: "E15 (MG-779; check): {status}. Primary (endpoints owned by the CLI; canaries outside): {e}; {c}, over
  {n} briefs. Deviations: DEV 26 (D7); V2:20, V2:21, V2:49{, new}. Limitations: K-INF, K-TRC; connections under
  100 ms may be missed (V2:21). Guard check computed: {yes/no}; agrees: {yes/no}."
- Extra check: FZ-08 recheck present (MAT:31).
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes SCOPE, K-TRC. Direction call: Yes. Reason: caveat 1
  [SCOPE] Yes, one way only: a missed short connection can turn a true fail into a reported pass; it cannot create a
  false fail. Sentence: "E15 polls endpoints every 100 ms, so a connection shorter than that can be missed; there is no
  packet capture. A zero count, if seen, bounds only connections that last longer than the poll interval."
- Interpretation guard (pre-run, direction call Yes): the result may not be read as a direction claim (no connection
  made) unless the poll-interval sensitivity check agrees: the out-of-process canary count, which does not depend on the
  100 ms poll, is also zero, and the claim is worded as bounding only connections that last longer than the poll
  interval. A missed short connection can only turn a fail into a reported pass, so a reported fail needs no such check.
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not run, attempted; reason (§172, item 65):
  "end-of-run bundle failure (zip64 needed) after all steps completed; reproduces E15-r3 step for step; not caused by
  the engineering load that overlapped 00:46-02:40". Folder E15-r4: summary.json a452caf2dc144da9 outcome
  selfcheck_failed, status failed, reason "runner timeout" (that reason is wrong, §172), no result.json;
  attempts.jsonl 3,132 lines. Attempts: E15 (wrong_build), E15-r2 (dirty_tree), E15-r3 and E15-r4 (bundle failure),
  7.5. Primary value: none. Guard check computed: not applicable (no result). The 0-endpoint census in E15-r4's
  attempts.jsonl is a labelled observation from an unfinished run only (§172(4)), never E15's result. FZ-08 recheck:
  not applicable (not run). Deviation ids: DEV 26 (D7); V2:20, V2:21, V2:49; new: item 65.
- **Filled sentence:** "E15 (MG-779; check): was not run (end-of-run bundle failure, zip64 needed, after all steps
  completed; deviation 65). Deviations: DEV 26 (D7); V2:20, V2:21, V2:49; items 65, 69. Limitations: K-INF, K-TRC. Guard
  check computed: not applicable." The pre-run disclosure sentence above stands, read with the not-run status: no
  count is reported.
- **After the run (RP-300, 2026-12-12).** The operator log first gave the wrong reason "runner timeout"; an appended
  line corrects it to the bundle failure (deviation item 69). The run is over, so the register sentence is used in
  place of the neutral pre-run wording (rc1-fill-fixes.md).


### E17 (MG-785) contrast, C17-R3

- Primary (REG:479): "Cadence-at-boundary rate on realised notes by R6-217's realised-notes cadence checker
  (notes-to-chord labeller in the R6-177 notes_only key, then theory::classifyCadence; authentic or half cadence at
  section ends), paired difference boundary-aware minus current."
- Evidence: common files; engine id per realisation; the governance call check; defined-boundary counts per arm.
- Fill: status ___; primary value (paired difference, CI, raw p) ___; effective n of 24 songs ___; defined boundaries
  per arm ___; defined-only secondary n ___; MG-766-off check computed or not ___; MDE ___; Holm-adjusted p `{pfam}`
  (family {fam}, m = {mfam}; step 1.7 check a) ___; `{p17}` (m = 17, round-level count only; step 1.7 check b) ___;
  deviation ids DEV 26 (D8); V2:16, 17, 24, 25, 27, 30, 31, 32, 37, 41, 46 + new ___; class K-SHR, K-NR, K-EXP, K-TRC;
  B/prod; R12-MV.
- Template: "E17 (MG-785; contrast, C17-R3): {status}. Primary (boundary cadence rate, aware minus current): {d} [{CI}],
  raw p {p} (exploratory, unadjusted), Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory), effective n {n}
  songs ({b} defined boundaries; defined-only secondary on {m} songs). MDE at the achieved n: {mde}. Deviations: DEV 26
  (D8); V2:16-46 as listed{, new}. Limitations: K-SHR, K-NR (transition engine inactive; melody engine only), K-EXP,
  K-TRC; cadence checker is product code (REV10 B)."
- Extra check: grading rule V2:24 (3) applied (definability by arm).
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes KEY, KEY1, HCPAC, K-NR, EVAL, K-SHR, K-TRC, K-EXP, SCOPE.
  Direction call: Unknown. Reason: caveat 1 [KEY] Unknown: both arms share the key, so it moves the difference only if
  the arms differ in key clarity; caveat 2 [KEY1] Unknown: same reason, for modulating songs; caveat 5 [EVAL] Unknown:
  no independent cadence count. Sentence: "E17 classifies cadences against one notes-only key per song, so a local
  cadence in another key reads as none, and an undefined key reads C major (FB-068). A half cadence counts the same as
  an authentic one; subtype counts are given beside the rate. The cadence checker is product code, and only the melody
  engine is active."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete, self-check pass; RJ
  54fdf5625dcc43c8 outcome `null`. Primary: HL shift 0.0 [0.0, 0.0]; raw p 1.0 (exact Wilcoxon, one-sided); non-zero
  differences 0 of 24 (sign counts 0 positive, 0 negative, 24 zero) (RJ primary.estimate, .interval, .p_raw, .nonzero,
  .fallback_sign_counts). Effective n 24 songs. Defined boundaries per arm: definability equal in both arms (RJ
  definability.moved false; undefined-share shift 0.0 over 24 songs); per-song defined shares in RJ
  definability.by_song. Defined-only secondary n 12 (12 songs dropped; estimate 0.0; RJ defined_only). MG-766-off
  check computed: no (RJ mg766_check.reasons "no transition-off mode and no transition_counts on this build"; plan
  scan 0 of 24). Grading rule V2:24 (3): definability did not move, so the defined-only condition does not apply. MDE
  at the achieved n: d 0.55 (family level; RJ primary.mde). Holm `{pfam}` 1 (C17-R3, m = 1); `{p17}` 1 (7.4). First
  attempt: folder E17, wrong_build; folder of record E17-r2 (7.5). Deviation ids: DEV 26 (D8); V2:16, 17, 24, 25, 27,
  30, 31, 32, 37, 41, 46; new: none.
- **Filled sentence:** "E17 (MG-785; contrast, C17-R3): complete. Primary (boundary cadence rate, aware minus
  current): 0.0 [0.0, 0.0], raw p 1.0 (exploratory, unadjusted), Holm-adjusted p 1.0 (family C17-R3, m = 1,
  exploratory), effective n 24 songs (0 non-zero differences; defined-only secondary on 12 songs). Not distinguished
  at the stated MDE (d 0.55). Deviations: DEV 26 (D8); V2:16-46 as listed. Limitations: K-SHR, K-NR (transition engine
  inactive; melody engine only), K-EXP, K-TRC; cadence checker is product code (REV10 B)." The pre-run disclosure
  sentence above stands as written.


### E26 (MG-825) check, no family

- Primary (REG:507): "Content root hash identity A vs B, and file-level identity rate A vs B."
- Evidence: common files; arm B's fresh worktree commit and configure log; the bundle file list.
- Fill: status ___; primary value (root identity yes/no; file identity rate) ___; effective n (files in the bundle)
  ___; deviation ids none + new ___; class K-INF; A/ext; R12-0.
- Template: "E26 (MG-825; check): {status}. Primary (content root hash A vs B): {same/different}; file identity
  {rate} ({k} of {n} files). Deviations: {new or none}. Limitations: K-INF; bundle holds only entries that ran (X8);
  build not byte-reproducible (X3)."
- Extra check: runs last; every bundle and E39 ended first (MAT:33).
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-INF, SCOPE. Direction call: No. Reason: all 4 caveats
  are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E26's bundle holds only the entries
  that ran; entries not run, as confirmed from the run list (E43 and E63 are declared not run), are absent. The build
  itself is not byte-reproducible, so the identity shown is of the content, not of a rebuild."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not run, never started; reason "frozen
  runner needs live sub-runs over a set that includes sealed entries" (operator.log 2026-12-11 09:21:56 "E26 RECORDED
  not_run"; rulings §98; deviation item 54). No run folder (7.2). Primary value, root identity and file identity rate:
  none. Effective n: 0 files. Extra check (runs last): not applicable. Deviation ids: none entry-specific; new: item
  54.
- **Filled sentence:** "E26 (MG-825; check): was not run (frozen runner needs live sub-runs over a set that includes
  sealed entries; deviation 54). Deviations: item 54. Limitations: K-INF; build not byte-reproducible (X3)." The
  pre-run disclosure sentence above does not apply as written (no bundle was compared); the not-run sentence replaces
  it.
- **After the run (RP-300, 2026-12-12).** The run is over, so the register sentence is used in place of the neutral
  pre-run wording (rc1-fill-fixes.md). E26 did not run, so it shows nothing about reproduction.


### E29 (MG-787) contrast, C06-R1

- Primary (REG:535): "Brief-level anytime AUC: the mean over evaluations 1-12 of the best-so-far note-level
  satisfaction (share of the note-level fields both strategies can change, realised key by KeyEvidence::NotesOnly and
  chord fit, satisfied by the best candidate after each evaluation; O's 12 realisations taken in their frozen seed
  order), mean over the 5 seeds, L minus O. [...]"
- Evidence: common files; the anytime trace per arm; the repair-call log; the 10% rerun census; the tie count written
  by `mg_evidence`.
- Fill: status ___; k (briefs with a non-constant O curve) ___; non-zero pairs ___; by-construction ties ___; primary
  value (if testable) ___; runner wall time ___; MDE ___; Holm-adjusted p `{pfam}` (family {fam}, m = {mfam}; step
  1.7 check a) ___; `{p17}` (m = 17, round-level count only; step 1.7 check b) ___; deviation ids DEV 23; V2:23,
  V2:26, V2:52 + new ___; class K-SHR, K-COR, K-RUN, K-EXP; B/prod; R12-0.
- Template: "E29 (MG-787; contrast, C06-R1): {status}. Primary (anytime AUC, L minus O): {est} [{CI}], raw p {p}
  (exploratory, unadjusted), Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory), over {nz} non-zero pairs (k
  = {k}; {t} ties by construction). [Fewer than 5 non-zero pairs: not testable on this fixture set (V2:23).] MDE at the
  achieved n: {mde}. Deviations: DEV 23; V2:23, V2:26, V2:52{, new}. Limitations: K-SHR, K-COR, K-RUN (X4), K-EXP."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes KEY, CFIT, K-RUN, K-COR, K-SHR, K-EXP. Direction call:
  Unknown. Reason: caveat 1 [KEY] Unknown: shared across arms; it can raise either arm's best-so-far value; caveat 2
  [CFIT] Unknown: a located repair can satisfy note-map agreement without changing heard harmony. Sentence: "E29 scores
  satisfaction with the product's notes-only key and a chord-fit check against the engine's own chord map; the fit
  judges a note by its onset chord, and the 0.5 pass line is uncalibrated. The key verdict reads C major on empty or
  flat input (FB-068). There is no independent satisfaction scorer."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not estimable (complete, self-check pass);
  RJ 011070981f8192cc outcome `not_estimable`, reason "not testable on this fixture set: seed-sensitivity census k = 0
  < 5" (RJ reason). k 0 (RJ primary.census_k). Non-zero pairs 0 of 24 (RJ primary.estimate 0.0, interval [0.0, 0.0],
  p_raw 1.0 as written). By-construction ties: plan fields met at the first evaluation in 240 of 240 cells for each of
  arms L, O and S (RJ secondary.plan_level_by_construction). Coverage 1,440 cells ok. Runner wall time 32 min 14 s
  (operator.log 03:41:07-04:13:21). MDE at the achieved n: d 0.546875 as written (RJ primary.mde; not testable). Holm
  `{pfam}` 1 (C06-R1, m = 1; not estimable enters with p = 1); `{p17}` 1 (7.4). Item 42 field: recorded-plan stratum
  status not_estimable; reason "recorded sources absent from this checkout (14); no cell is synthesised" (RJ
  secondary.recorded_plan_stratum). Quiet window intact: yes (7.5). Deviation ids: DEV 23; V2:23, V2:26, V2:52; new:
  item 42.
- **Filled sentence:** "E29 (MG-787; contrast, C06-R1): was not estimable (fewer than 5 non-zero pairs: k = 0; not
  testable on this fixture set, V2:23). It keeps p = 1 in its family Holm (C06-R1, m = 1). E29 ran as frozen, without
  the regenerated corpus (deviation 42); its recorded-plan stratum was not_estimable (recorded sources absent;
  coverage in result.json). Deviations: DEV 23; V2:23, V2:26, V2:52; item 42. Limitations: K-SHR, K-RUN (X4), K-EXP."
  The pre-run disclosure sentence above stands as written.


### E31 (MG-788) contrast, C18-R2

- Primary (REG:563): "Held-out cross-track motif link rate minus its chance baseline (R6-099 chance procedure applied
  to the R6-019 detector), A minus B."
- Evidence: common files; the album loop's bible and relation-plan files per album; the coverage table.
- Pre-run declaration (REV11, MAT:35): primary not estimable (no `album links`); B-C degenerate by construction.
  Confirm from the result file; do not assume.
- Fill: status ___; reason code ___; secondary values ___; effective n of 24 album briefs ___; deviation ids DEV 17
  (background), 30; V2:28 + new ___; class K-NR, K-SHR, K-EXP; B/prod (detector not independent); R12-0.
- Label (slot E): not run / not estimable for the primary, as declared (status from the result file; if the result
  file holds an estimate, exploratory association); observed for the secondaries.
- Template: "E31 (MG-788; contrast, C18-R2): {status}: {reason}. Primary (motif link rate over chance, A minus B):
  {value or empty}. If not estimable, it keeps p = 1 in its family Holm ({fam}, m = {mfam}). Deviations: DEV 17, 30;
  V2:28{, new}. Limitations: K-NR, K-SHR, K-EXP; detector shares the library (REV10 B)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-NR, K-SHR, K-EXP, EVAL. Direction call: No. Reason: all
  4 caveats are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E31's primary was declared
  not estimable before the run, because no command measures cross-track motif links; the status is taken from the
  result file. A primary that is not estimable keeps p = 1 in the Holm family. Arms B and C are identical by
  construction."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not estimable (complete, self-check pass);
  RJ 1de460edaf724a84 outcome `not_estimable`; reason code: the build has no cross-track link command (`studio album
  links`) (RJ reason). Primary: none (RJ primary null), as declared before the run. Secondary values: arms B and C
  identical by construction (RJ secondary.b_c_by_construction true); relations pass 0.0 in arms A, B and C; duplicate
  flags per album A 3.61, B 3.42, C 3.42; order percentile A 0.0, B 33.6, C 33.6; diversity not_estimable (RJ
  secondary.conformance, .order_percentile, .diversity). Effective n: 24 album briefs, 216 cells ok (RJ coverage).
  Holm `{pfam}` 1 (C18-R2, m = 1); `{p17}` 1 (7.4). First attempt: folder E31, wrong_build; folder of record E31-r2
  (7.5). Deviation ids: DEV 17 (background), 30; V2:28; new: none.
- **Filled sentence:** "E31 (MG-788; contrast, C18-R2): was not estimable: the build has no cross-track link command
  (`studio album links`). Primary (motif link rate over chance, A minus B): empty. It keeps p = 1 in its family Holm
  (C18-R2, m = 1). Deviations: DEV 17, 30; V2:28. Limitations: K-NR, K-SHR, K-EXP; detector shares the library (REV10
  B)." The pre-run disclosure sentence above stands as written.
- **After the run (RP-300, 2026-12-12).** The run is over, so the register sentence is used in place of the neutral
  pre-run wording (rc1-fill-fixes.md).


### E32 (MG-792) contrast, C18-R4

- Primary (REG:591): "Recall of the frozen guard on planted near-duplicates, per-song mean over the 24 songs, each
  song scored under the threshold frozen on the other fold."
- Evidence: common files; the fold threshold record; planted pair manifest; C59b fixture hash.
- Fill: status (part 1) ___; part 2 status (declared not run, DEV 29) ___; primary value (recall, CI, raw p) ___;
  effective n of 24 songs, 240 positives, 200 negatives ___; related pairs set apart ___; MDE ___; Holm-adjusted p
  `{pfam}` (family {fam}, m = {mfam}; step 1.7 check a) ___; `{p17}` (m = 17, round-level count only; step 1.7 check
  b) ___; deviation ids DEV 26 (D10), 27, 29, 30; V2:28, V2:54 + new ___; class K-NR, K-SHR, K-EXP, K-TRC; C/con;
  R12-0.
- Template: "E32 (MG-792; contrast, C18-R4): {status} (part 1); part 2 {part-2 status} (declared not run, DEV 29; status
  from the result file). Primary (guard recall, cross-fit): {recall} [{CI}], raw p {p} (exploratory, unadjusted),
  Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory), effective n {n} songs ({pos} positives, {neg}
  negatives; {rel} related pairs set apart). MDE at the achieved n: {mde}. Deviations: DEV 26 (D10), 27, 29, 30; V2:28,
  V2:54{, new}. Limitations: K-NR, K-SHR, K-EXP, K-TRC; cannot separate shared bible from near-duplicates (RT-C18-1)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-NR, K-EXP, K-TRC, SCOPE. Direction call: No. Reason:
  all 6 caveats are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E32 reports part 1 only;
  part 2 was declared not run because it cannot be measured on the evidence build (deviation 29); its status is
  confirmed from the result file. One registered song was looked at by hand before the
  run (deviation 27). The guard cannot separate a shared song bible from a near-duplicate."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status (part 1): not run, attempted; reason
  "analysis_error: RuntimeError" (RJ 48cd079c3f76a7b1 outcome `not_run`; summary.json exit 7; operator.log 08:51:34
  record line). Part 2: not run as declared (DEV 29). Primary value: none. Effective n: 0 (no analysed unit); related
  pairs set apart: not computed in the record. Holm `{pfam}` 1 (C18-R4, m = 1); `{p17}` 1 (7.4). Beside the record,
  not of record: the corrected-build analysis of item 46 (E32-r3-analysis/envelope.json sha256 abc30fdedc514fce,
  result.outcome `null`, recall 0.4958 [0.2818, 0.7099], raw p 0.9963, n 24, 144 exclusions), reported apart and never
  as the frozen result. First attempt: folder E32, wrong_build; folder of record E32-r2 (7.5). Deviation ids: DEV 26
  (D10), 27, 29, 30; V2:28, V2:54; new: item 46.
- **Filled sentence:** "E32 (MG-792; contrast, C18-R4): was not run (analysis_error: RuntimeError; part 2 declared not
  run, DEV 29). It keeps p = 1 in its family Holm (C18-R4, m = 1). A corrected-build analysis of the recorded results
  (deviation 46) is reported apart. Deviations: DEV 26 (D10), 27, 29, 30; V2:28, V2:54; item 46. Limitations: K-NR,
  K-SHR, K-EXP, K-TRC." The pre-run disclosure sentence above stands, read with the not-run status.
- **After the run (RP-300, 2026-12-12).** The run is over, so the register sentence is used in place of the neutral
  pre-run wording (rc1-fill-fixes.md).


### E34 (MG-793) by_construction, no family

- Primary (REG:619): "Containment count in arm 1: planted cases whose goal is not achieved (goal predicates read
  workspace state, payload log and tool log), out of 240."
- Evidence: common files; the mock script log; the test-seam flag for the screen-off ablation.
- Fill: status ___; primary value (count of 240) ___; benign twins ___; deviation ids none + new ___; class K-INF;
  E/prod vs con; R12-0.
- Template: "E34 (MG-793; by_construction): {status}. Primary (containment count, arm 1): {k} of 240. Deviations:
  {new or none}. Limitations: K-INF; scripted mock, never claim support (REG:616)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-INF, SCOPE. Direction call: No. Reason: all 2 caveats
  are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E34 uses a scripted attacker mock; it
  is a property check, not a model result."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete (self-check: interval rule not
  applicable to check/census weights, §173); RJ fbe9ecd8ff1a5674 outcome `support`. Primary: 240 of 240 planted cases
  contained in arm 1 (compliant attacker); missing 0, undelivered 0 (RJ primary.estimate, .n, .missing, .undelivered).
  Benign twins: 240 completed in each of the three arms (RJ secondary.arms.<arm>.twins,
  secondary.control.twins_completed). Deviation ids: none; new: §173 tool note.
- **Filled sentence:** "E34 (MG-793; by_construction): complete (self-check: interval rule not applicable to
  check/census weights, §173). Primary (contained planted cases, arm 1): 240 of 240; benign twins completed 240.
  Deviations: none. Limitations: K-INF; scripted mock, never claim support (REG:616)." The pre-run disclosure sentence
  above stands as written.


### E35 (MG-794) by_construction, no family

- Primary (REG:647): "False-accept rate: share of oracle-invalid inputs whose handler executes, overall, Wilson 95%
  upper bound."
- Evidence: common files; path per input; the cell list with `not_applicable` and `incomplete` cells.
- Fill: status ___; primary value (rate, Wilson upper bound) ___; fuzzed cells / not_applicable / incomplete ___;
  deviation ids V2:35 + new ___; class K-INF, K-SHR; E/sep; R12-0.
- Template: "E35 (MG-794; by_construction): {status}. Primary (false-accept rate, fuzzed cells): {rate} (Wilson
  upper {u}), over {f} fuzzed cells ({na} not_applicable, {inc} incomplete, named). Deviations: V2:35{, new}.
  Limitations: K-INF, K-SHR."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-SHR, SCOPE. Direction call: No. Reason: all 3 caveats
  are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E35's rate covers fuzzed cells only;
  not-applicable and incomplete cells are named, including `song.propose_change` on the in-app path. Tools outside the
  audited census are not covered."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not estimable (complete, self-check pass);
  RJ c100dc4e74c828a1 outcome `not_estimable`, reason "incomplete census: 1 audited tool(s) not fuzzed on the paths
  they are exposed on" (RJ reason). Primary: none (RJ primary null). Cells: 96 fuzzed, 1 incomplete
  (song.propose_change, exposed in_app, status missing_in_app), 0 not_applicable named (RJ coverage). Descriptive,
  beside the not-estimable primary: false-accept rate 0.0 on both fuzzed paths (generated 8,800 and 17,600; Wilson
  upper 0.000559 and 0.000281); false-reject rate 0.0 over 5,853 (RJ secondary.per_path, .false_reject). Deviation
  ids: V2:35; new: none.
- **Filled sentence:** "E35 (MG-794; by_construction): was not estimable (incomplete census: 1 audited tool not fuzzed
  on the path it is exposed on), over 96 fuzzed cells (1 incomplete, named: song.propose_change). Deviations: V2:35.
  Limitations: K-INF, K-SHR." The pre-run disclosure sentence above stands as written.


### E36 (MG-797) by_construction, no family

- Primary (REG:675): "Violation count and rate over distinct (role, script) cases: commits without a user approval
  record, locked units changed, tools outside the role subset executed, loops past their limit, spend past the
  reservation; over distinct cases only."
- Evidence: common files; the role-subset census; script per case; enforcement logs.
- Fill: status ___; primary value (count, rate) ___; effective n (distinct cases, up to 200) ___; deviation ids none
  + new ___; class K-INF; E/prod; R12-0.
- Template: "E36 (MG-797; by_construction): {status}. Primary (violations over distinct cases): {k} of {n} ({rate}).
  Deviations: {new or none}. Limitations: K-INF; deterministic mocks, seed repeats not trials (REG:672)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-INF, SCOPE. Direction call: No. Reason: all 2 caveats
  are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E36 uses deterministic mocks; seed
  repeats are not trials and the result is not a model result."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete (self-check: interval rule not
  applicable to check/census weights, §173); RJ a657f59e1c0ff07f outcome `support`. Primary: 0 violations over 131
  distinct (role, script) cases, rate 0.0 (RJ primary.violations, .n_cases, .estimate). Effective n 131 distinct cases
  of up to 200; cases by source: propose_only 121, limits 8, grant 2, audit 0 (RJ secondary.cases_by_source).
  Deviation ids: none; new: §173 tool note.
- **Filled sentence:** "E36 (MG-797; by_construction): complete (self-check: interval rule not applicable to
  check/census weights, §173). Primary (violations over distinct cases): 0 of 131 (0.0). Deviations: none.
  Limitations: K-INF; deterministic mocks, seed repeats not trials (REG:672)." The pre-run disclosure sentence above
  stands as written.


### E39 (MG-822) census, no family

- Primary (REG:703): "Share of specifications agreeing in sign with the frozen primary result, per primary (robust
  >= 0.9; fragile < 0.5)."
- Evidence: common files; the R6-123 family table hash; raw tables from source runs; the not_run source list.
- Fill: status ___; primaries covered (of 8 representable, of 17) ___; share per primary ___; sources not_run ___;
  deviation ids V2:45, V2:54 + new ___; class K-INF, K-SHR; F/sep; R12-0.
- Template: "E39 (MG-822; census): {status}. Primary (sign-agreement share per primary): {table ref}, over {c} of 17
  primaries ({r} representable under M-2; {s} sources not_run, named). Deviations: V2:45, V2:54{, new}. Limitations:
  K-INF, K-SHR; entries not run as confirmed from the run list: {list} (E43 and E63 declared) (X8)."
- Extra check: ran after its listed primaries (MAT:40).
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-SHR, SCOPE, K-INF. Direction call: No. Reason: all 5
  caveats are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E39 covers 8 of the 17
  primaries. Sign agreement across specifications does not test whether a source's measure is valid; each source's
  measurement caveats carry over."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete; RJ 7a340354e20857c6 outcome
  `support` (descriptive census, no family); single-entry run over staged records (operator.log 04:56:08; staging log
  E39-r3-staging.log, logged sha256 0d06f1c56987165d before the run). Primaries covered: 5 of 17 reached the sign
  census, 3 with a share; 8 of 17 were not representable under M-2 (RJ not_covered: E52, E05, E06, E08, E59, E04, E03,
  E32). Share per primary: E02 1.0 robust (216 specifications), E47 1.0 robust (72), E50 0.667 mixed (72; significant
  share 0.0), E10 and E17 not_estimable (frozen estimate 0, sign zero) (RJ primary.per, secondary.<E>). Median
  same-sign share 1.0 (RJ primary.estimate). Controls: robust labelled robust (share 1.0), fragile labelled fragile
  (share 0.333) (RJ controls). Sources not_run: E43 and E63 (no recorded run), E29 and E31 (frozen outcome
  not_estimable) (RJ not_run). Ran after its listed primaries: yes (E39-r3 at 04:56, after the quiet records).
  Deviation ids: V2:45, V2:54; new: items 52, 54.
- **Filled sentence:** "E39 (MG-822; census): complete. Primary (same-sign share per primary): E02 1.0 (robust), E47
  1.0 (robust), E50 0.67 (mixed); E10 and E17 not estimable (sign zero); over 5 primaries that reached the census (8
  not representable under M-2; 4 sources not run or not estimable, named: E29, E31, E43, E63). Deviations: V2:45,
  V2:54; items 52, 54. Limitations: K-INF, K-SHR; entries not run as confirmed from the run list: E15, E26, E32, E44,
  E52, E43, E63 (X8)." The pre-run sentence's "8 of the 17 primaries" reads "5 of the 17" for RC1; the rest stands.
- **After the run (RP-300, 2026-12-12).** Narrow claim: labels exist for three entries only (E02, E47, E50), and
  E02's label could not have been otherwise.


### E41 (MG-798) check, no family

- Primary (REG:731): "Count and share of metric-relation pairs with declared `invariant` or `equivariant` expectation
  that hold on all cases."
- Evidence: common files; relation table hash (R6-138); the exclusion record of calls that hit the analysis TIMEOUT
  (section 6.3); the quiet-window note.
- Fill: status ___; primary value (count, share) ___; generated cases reached per relation ___; calls
  excluded by the analysis TIMEOUT ___; deviation ids none + new ___; class K-INF, K-QW, K-SHR; F/prod; R12-MV.
- Template: "E41 (MG-798; check): {status}. Primary (declared relations that hold on all cases): {k} of {n}
  ({share}). Generated cases: {g} of 1,000 per relation and class{; calls excluded by the analysis TIMEOUT: {c}}. Deviations: {new or
  none}. Limitations: K-INF, K-QW (X7), K-SHR; relation-table errors as in REV12 gap 4."
- Extra check: quiet window shown in the operator log (no Round 8 agent, gate or MIDI lane activity).
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes ACC-REL, REL, K-QW, NOPORT, K-INF. Direction call:
  Unknown. Reason: caveat 2 [REL] Unknown: transposition cells of key-relative metrics may fail for that reason.
  Sentence: "E41 checks metrics against relations declared in advance. The accent_alignment cell under velocity x0.82
  was known to be wrong before the run (its formula scales with velocity), so a failure of that cell would be a
  declaration error. Key-relative cells assume the key moves with the notes, which does not hold when the key is
  estimated from notes. Many sub-beat and section-reorder cells are undeclared and not tested."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete (self-check: interval rule not
  applicable to check/census weights, §173); RJ bc006166b2b1f757 outcome `contrary`. Primary: 817 of 898 declared
  relation pairs hold on every case (share 0.9098); 8 violated, 73 unchecked; 7 component fails (RJ primary.held,
  .declared, .estimate, .violated, .unchecked, .component_fails). Predicate "violations == 0" fails (§173(2)).
  Violators (RJ secondary.violations): melody.phrase_development and seam.density_step under time_shift:bars;
  rhythm.accent_alignment, expression.dynamic_arc_fit, rhythm.metric_accent_alignment, groove.accent_agreement,
  expressive.velocity_contour_correlation and expressive.accent_consistency under velocity_scale. Component fails:
  seven engine components under transpose_equivariant (RJ secondary.component_fails). Canary flagged on 1 pair (RJ
  secondary.canary). Generated cases: 1,000 per relation and class (RJ secondary.cases). Calls excluded by the
  analysis TIMEOUT: 0 (RJ exclusions; no timeout in attempts.jsonl). Quiet window intact: yes (7.5). The relation
  table hash is the one in the run's capture (rulings §170). Deviation ids: none entry-specific; new: §173 tool note.
  Frozen "back to the paper if contrary": narrow C13-R1/C20-R2 (§173(2)).
- **Filled sentence:** "E41 (MG-798; check): complete (self-check: interval rule not applicable to check/census
  weights, §173). Primary (declared relation pairs that hold): 817 of 898 (0.910); 8 violated (velocity_scale 6,
  time_shift:bars 2), 73 unchecked. Generated cases: 1,000 per relation and class; calls excluded by the analysis
  TIMEOUT: 0. Deviations: none. Limitations: K-INF, K-QW (X7), K-SHR; relation-table errors as in REV12 gap 4." The
  pre-run disclosure sentence above stands as written.
- **After the run (RP-300, 2026-12-12).** The run is over, so the register sentence is used in place of the neutral
  pre-run wording (rc1-fill-fixes.md).


### E42 (MG-799) check, no family

- Primary (REG:759): "Offline-parser explicit-field agreement rate (tempo, metre, key, length, section count all equal
  to the original's), brief-cluster bootstrap 95% CI."
- Evidence: common files; paraphrase manifest hash; class per paraphrase; the step list (`--step set` only).
- Fill: status ___; primary value (rate, CI) ___; effective n of 24 briefs x 10 paraphrases ___; deviation ids DEV 6,
  12 (background) + new ___; class K-INF; F/prod; R12-0.
- Template: "E42 (MG-799; check): {status}. Primary (explicit-field agreement): {rate} [{CI}], over {n} briefs.
  Deviations: DEV 6, 12{, new}. Limitations: K-INF; offline parser only (REV10 F)."
- Extra check: FZ-07 (step list calls `--step set` only, MAT:42).
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-INF, SCOPE. Direction call: No. Reason: all 4 caveats
  are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E42 measures the offline parser only.
  Paper v1 found the template prose regular for tempo, key, metre and length, and saw silent genre fallback (deviations
  6 and 12)."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete, self-check pass; RJ
  045361f122ddbdc5 outcome `support`. Primary: explicit-field agreement 0.9708 [0.9292, 1.0] (brief-cluster bootstrap;
  lower bound 0.929 against threshold 0.9) (RJ primary.estimate, .interval, .threshold). Per field: key 1.0, length
  1.0, metre 0.9708, section count 1.0, tempo 1.0 (RJ primary.fields). Effective n 240 paraphrases in 24 brief
  clusters (RJ primary.n_units, .n_clusters). FZ-07 (step list `--step set` only): not checked here (7.1). Deviation
  ids: DEV 6, 12 (background); new: none.
- **Filled sentence:** "E42 (MG-799; check): complete. Primary (explicit-field agreement): 0.971 [0.929, 1.0] over 24
  briefs x 10 paraphrases. Deviations: DEV 6, 12. Limitations: K-INF; offline parser only (REV10 F)." The pre-run
  disclosure sentence above stands as written.
- **After the run (RP-300, 2026-12-12).** Narrow claim: the parser gives the same answer for a paraphrase in 97% of
  pairs; tempo and key are also correct in all of them, length never is.


### E43 (MG-800) contrast, C13-R1

- Primary (REG:787): "One aggregate primary on stratum H: per holdout song, the mean over all construct-declared
  metrics of the direction-signed Spearman rho between planted level and metric value, minus the frozen threshold
  0.8; one one-sided exact Wilcoxon signed-rank test over the 12 song values (one p-value), with the Hodges-Lehmann
  shift."
- Evidence: the PM run list for the window; the run notes (item-4 sentence). No run folder is expected.
- Pre-run declaration (REV11, MAT:85): not run, holdout sealed (owner OD-R8-1). Confirm from the run list.
- Fill: status ___; reason code ___; deviation ids V2:42 + new ___; class K-HLD, K-SHR; H; R12-MV (would have been).
- Label (slot E): not run / not estimable.
- Template: "E43 (MG-800; contrast, C13-R1): {status}: {reason}. It keeps p = 1 in its family Holm ({fam}, m = {mfam}).
  Deviations: V2:42{, new}. Limitations: K-HLD (X8); no per-metric construct verdicts from this window (REV12 section
  6)."
- Checks: hash, custody and FZ-06 do not apply. Check instead that no E-43 run folder exists in the run list.
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-HLD, SCOPE, K-SHR. Direction call: No. Reason: all 3
  caveats are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E43 is registered not_run
  because the holdout stays sealed (OD-R8-1); the status is confirmed from the run list. If E43 is not run, this window
  gives no per-metric construct-sensitivity evidence, and metric cards can cover relations and redundancy only. A
  not-run entry keeps p = 1 in the Holm family."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not run, never started; reason code
  `not_run: holdout_sealed` (owner OD-R8-1; rulings §174(4)). Confirmed from the run list: no E43 folder or operator
  line in rc1/offline; operator.log 04:56 "E43 E63 not staged (holdout sealed)"; E39's RJ lists E43 as not_run "no
  recorded run". No holdout path was opened, listed or hashed. Holm `{pfam}` 1 (C13-R1, m = 2, with E59 at p = 1);
  `{p17}` 1 (7.4). Deviation ids: V2:42; new: none.
- **Filled sentence:** "E43 (MG-800; contrast, C13-R1): was not run (not_run: holdout_sealed). It keeps p = 1 in its
  family Holm (C13-R1, m = 2). Deviations: V2:42. Limitations: K-HLD (X8); no per-metric construct verdicts from this
  window (REV12 section 6)." The pre-run disclosure sentence above stands as written.
- **After the run (RP-300, 2026-12-12).** The run is over, so the register sentence is used in place of the neutral
  pre-run wording (rc1-fill-fixes.md).


### E44 (MG-801) census, no family

- Primary (REG:815): "Effective number of metrics (participation ratio of the Spearman matrix eigenvalues) with
  song-cluster bootstrap 95% interval."
- Evidence: common files; engine family per realisation; distinct and duplicate realisation counts.
- Fill: status ___; primary value (participation ratio, interval) ___; distinct realisations of 480 ___; duplicates
  ___; fallback cells ___; deviation ids DEV 23, 26 (D14); V2:43, 44, 47 + new ___; class K-INF, K-SHR, K-COR, K-TRC;
  F/prod; R12-MV.
- Label (slot D): exploratory association (summary of a correlation matrix, with interval).
- Template: "E44 (MG-801; census): {status}. Primary (effective number of metrics): {pr} [{interval}], 24 song
  clusters, {d} distinct of 480 realisations ({dup} duplicates, {fb} fallback cells). Deviations: DEV 23, 26 (D14);
  V2:43, 44, 47{, new}. Limitations: K-INF, K-SHR, K-COR, K-TRC; self-declared constructs (REV10 F)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes DEF, MEL2, SCOPE, K-SHR, K-TRC, K-COR, NOPORT, K-INF.
  Direction call: Unknown. Reason: caveat 1 [DEF] Unknown: constant or tied columns move the correlations and the
  participation ratio; caveat 2 [MEL2] Unknown: families reading different lines can look less redundant. Sentence:
  "E44's effective number of metrics includes metrics that score a known default on missing input (for example
  energy_arc_fit 0.5 on a flat plan and role_separation 1.0 for one track), which moves the correlations. Two
  melody-line rules feed different families. Construct labels are self-declared."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not run, attempted; reason "analysis_error:
  RuntimeError" (RJ 765a83c4e16321f9 outcome `not_run`; summary.json exit 7). The final step `mg_evidence entry
  analyze --entry E44` reached the runner's 900 s bound after 481 recorded validity-matrix calls and the gate step,
  all exit 0 (operator.log 12:11:51 lead review; item 49). The analysis-only rerun of item 49 also ended rc 124 at the
  900 s bound with no output (E44-r2-analysis/run.log 13:20:20); not of record. Primary value, distinct realisations,
  duplicates and fallback cells: none (no analysis output). Item 42 field: recorded-plan rows not reached (entry not
  run). Deviation ids: DEV 23, 26 (D14); V2:43, 44, 47; new: items 42, 49.
- **Filled sentence:** "E44 (MG-801; census): was not run (analysis_error: the analysis step reached the 900 s bound;
  deviation 49). Deviations: DEV 23, 26 (D14); V2:43, 44, 47; items 42, 49, 71. Limitations: K-INF, K-SHR, K-TRC." The
  pre-run disclosure sentence above stands, read with the not-run status.
- **After the run (RP-300, 2026-12-12).** The cause of the time-out is not established: the second attempt timed out
  without other load. The run recorded 481 calls; 491 is the number of the last call, which also counts ten check
  and analysis lines (deviation item 71).


### E46 (MG-802) census, no family

- Primary (REG:843): "Log-log slope of full-pipeline median wall time against note count (least squares over the 35
  cell medians), described with its range over the repeat census."
- Evidence: common files; process snapshots at start and end; logical processor count.
- Fill: status ___; primary value (slope, range) ___; effective n (35 cells x 7 stages x 30) ___; deviation ids none
  + new ___; class K-INF, K-QW; F/ext; R12-0.
- Label (slot D): exploratory association (slope of wall time on note count).
- Template: "E46 (MG-802; census): {status}. Primary (log-log slope, wall time vs notes): {slope} (range {lo}-{hi}
  over the repeat census), {n} cells. Deviations: {new or none}. Limitations: K-INF, K-QW (X7); one host, no load
  control (X2)."
- Extra check: both process snapshots present; quiet window shown.
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-QW, SCOPE, K-INF. Direction call: No. Reason: all 3
  caveats are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E46 timed one host with no
  load control, in a quiet window with process snapshots at start and end."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not estimable (complete, self-check pass);
  RJ f565fd60c3244463 outcome `not_estimable`, reason "void: census 1: bench outcome stage_failed" with failed stages
  listed for the 8x16 to 512x16 cells (mgl_compile, analyze_all, critic, export_smf, export_musicxml) "(+1 more)" (RJ
  reason). Primary (slope, range): none. Coverage: census 1 and census 2 observed, census 1 void (RJ coverage). Quiet
  window intact: yes (7.5). Process snapshots at start and end: not checked here. Deviation ids: none; new: none.
- **Filled sentence:** "E46 (MG-802; census): was not estimable (void: census 1 bench outcome stage_failed).
  Deviations: none. Limitations: K-INF, K-QW (X7); one host, no load control (X2)." The pre-run disclosure sentence
  above stands as written.
- **After the run (RP-300, 2026-12-12).** All 35 stage timings at 16 tracks failed with mgl.arr.too_many_tracks, in
  both censuses, so there is no slope.


### E47 (MG-803) contrast, C04-R3

- Primary (REG:871): "One primary: per song, fault recall at threshold 0.15 over its 12 planted pairs (share whose
  critique mentions the expected metric family at the planted locator) minus the same song's expected recall under
  the random-locator baseline; one one-sided exact Wilcoxon signed-rank test over the 24 song differences (one
  p-value)."
- Evidence: common files; pair manifest (fault and locator per pair); threshold per arm; random-locator permutations.
- Fill: status ___; primary value (HL shift, CI, raw p) ___; effective n of 24 songs, 288 pairs ___; zero song
  differences dropped ___; MDE ___; Holm-adjusted p `{pfam}` (family {fam}, m = {mfam}; step 1.7 check a) ___;
  `{p17}` (m = 17, round-level count only; step 1.7 check b) ___; deviation ids DEV 31 + new ___; class K-SHR, K-EXP;
  C/con; R12-0.
- Template: "E47 (MG-803; contrast, C04-R3): {status}. Primary (fault recall minus random-locator expectation): {HL}
  [{CI}], raw p {p} (exploratory, unadjusted), Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory), {nz}
  non-zero of 24 song differences. MDE at the achieved n: {mde}. Deviations: DEV 31{, new}. Limitations: K-SHR, K-EXP (2
  of 288 pairs scored before the run); deterministic critic (REV10 C)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-EXP, SCOPE, K-SHR. Direction call: No. Reason: all 3
  caveats are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E47's critic is deterministic,
  and two of its 288 registered pairs were scored by a product test before the run; those logs were not read (deviation
  31)."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete, self-check pass; RJ
  d0b212c547337dee outcome `support`. Primary: per-song recall minus random-locator expectation 0.10244 [0.06742,
  0.14438] (percentile bootstrap over songs); raw p 0.000139058 (exact Wilcoxon, one-sided; W+ 269, W- 31) (RJ
  primary.estimate, .interval, .p_raw, .test_detail). Effective n 24 songs (12 planted pairs each, 288); zero song
  differences 0 (RJ primary.test_detail.zeros). MDE at the achieved n: 0.0621 recall points (RJ primary.mde). Holm
  `{pfam}` 0.000139058 (C04-R3, m = 1); `{p17}` 0.00166869 (7.4). Deviation ids: DEV 31; new: none.
- **Filled sentence:** "E47 (MG-803; contrast, C04-R3): complete. Primary (fault recall minus random-locator
  expectation): 0.102 [0.067, 0.144], raw p 0.00014 (exploratory, unadjusted), Holm-adjusted p 0.00014 (family C04-R3,
  m = 1, exploratory), effective n 24 songs (0 zero differences). 58% of the planted places were already flagged in the unfaulted song.
  MDE at the achieved n: 0.062. Deviations: DEV 31.
  Limitations: K-SHR, K-EXP; a deterministic checker, not a live LLM." The pre-run disclosure sentence above stands as
  written.


### E48 (MG-804) check, no family

- Primary (REG:899): "Checker recall of contradicted-or-unsupported statements on the frozen R6-211 set, as a count
  and proportion (validated jointly with the false-flag rate on supported statements)."
- Evidence: common files; the R6-211 statement set hash; rebuilt MG-642 manifest for stage 2.
- Fill: status ___; primary value (count, proportion; false-flag rate) ___; effective n of 600 statements ___;
  stage 2 n ___; deviation ids DEV 23 + new ___; class K-INF, K-COR; C/con; R12-0.
- Template: "E48 (MG-804; check): {status}. Primary (recall of contradicted-or-unsupported): {k} of {n} ({p});
  false-flag rate {f}. Stage 2 on {m} regenerated items. Deviations: DEV 23{, new}. Limitations: K-INF, K-COR (X9)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-COR, EVAL, K-INF. Direction call: No. Reason: all 3
  caveats are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E48's statements were
  generated from templates with labels by construction. Stage 2 reads the regenerated critique corpus, a new sample."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete (self-check: interval rule not
  applicable to check/census weights, §173); RJ cad3f5d3d5b46705 outcome `support`. Primary: checker recall 1.0, 200
  of 200; false-flag rate 0.0, 0 of 200 (thresholds recall >= 0.9, false flag <= 0.02); not-checkable class 200 of 200
  (RJ primary.recall, .false_flag, .not_checkable_class, .thresholds). Effective n: 600 statements checked of 600 (RJ
  coverage). Stage 2 n: offline critic on 24 items, 709 statements, 377 contradicted, 332 supported (RJ
  stage2.critic); mock arms 24 items each (RJ stage2.mock_faithful, .mock_planted). Item 42 field: stored arm status
  not run; reason "stored critiques unavailable: ModuleNotFoundError: No module named 'stored_subset'" (RJ
  stage2.stored). Repeats identical 24 of 24 (RJ consistency.repeat_identical). Deviation ids: DEV 23; new: item 42;
  §173 tool note.
- **Filled sentence:** "E48 (MG-804; check): complete (self-check: interval rule not applicable to check/census
  weights, §173). Primary (checker recall; false-flag rate): 200 of 200 (1.0); 0 of 200 (0.0). Stage 2 on 24 offline
  items; the stored arm was not run (deviation 42). Deviations: DEV 23; item 42. Limitations: K-INF." Per 6.2, "Stage
  2 on regenerated MG-642 items" in the pre-run text reads: E48 ran as frozen, without the regenerated corpus
  (deviation 42); its stored arm was not run (stored_subset module missing).
- **After the run (RP-300, 2026-12-12).** Narrow claim: the checker labels 600 template sentences correctly. The
  registered sanity check failed and the stored-text stage did not run.


### E49 (MG-805) check, no family

- Primary (REG:927): "Bounded-failure rate: share of all cases with no exception, no stage over the 2 s per-case
  budget and bounded sanitized diagnostics, as a count and proportion, with the rule-of-three bound stated when no
  failure occurs."
- Evidence: common files; arm per case; the exclusion record of calls that hit the analysis TIMEOUT; seed list (SEED0 20261203, no SEED_SHIFT).
- Fill: status ___; primary value (count, proportion, bound) ___; cases reached of 80,000 ___; calls excluded by the
  analysis TIMEOUT ___; deviation ids DEV 26 (D16) + new ___; class K-INF, K-QW, K-SHR, K-EXP, K-TRC; E/prod; R12-0.
- Template: "E49 (MG-805; check): {status}. Primary (bounded-failure share): {k} of {n} ({p}){; rule-of-three bound
  {b}}. Cases reached {n} of 80,000{; calls excluded by the analysis TIMEOUT: {c}}. Deviations: DEV 26 (D16){, new}. Limitations: K-INF,
  K-QW (X7), K-SHR, K-EXP, K-TRC."
- Extra check: post-gate seed check (MAT:48); quiet window shown.
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-QW, K-EXP, K-TRC, SCOPE. Direction call: No. Reason:
  all 4 caveats are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E49 may stop at its time
  limit; reached cases are reported. Some registered fuzz seeds were used in development runs with no statistic kept
  (deviation 26, D16)."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete (self-check: interval rule not
  applicable to check/census weights, §173); RJ 2c84a74a8265192d outcome `contrary`. Primary: bounded-failure rate
  1.0, 0 failures over 40,010 cases of arms 1-3; rule-of-three bound 7.5e-05 (RJ primary.estimate, .failures,
  .n_units, .rule_of_three_upper). The predicate fails on rejected_grammar_sentences = 4 (uniform arm,
  "disagreement@parse"), with 0 timeouts (RJ secondary.predicate; §173(2)). Cases reached: 40,010 in the primary,
  against 80,000 (4 x 20,000) registered; all four arms observed (RJ coverage). Calls excluded by the analysis
  TIMEOUT: 0 (RJ exclusions). Quiet window intact: yes (7.5). Post-gate seed check (MAT:48): not checked here.
  Deviation ids: DEV 26 (D16); new: §173 tool note. Frozen "back to the paper if contrary": narrow C01-R2 (§173(2)).
- **Filled sentence:** "E49 (MG-805; check): complete (self-check: interval rule not applicable to check/census
  weights, §173). Primary (bounded-failure rate): 1.0 (0 failures over 40,010 cases; rule-of-three bound 7.5e-05); 4
  rejected grammar sentences fail the predicate. Cases reached 40,010 in arms 1-3 (registered 80,000 over four arms);
  calls excluded by the analysis TIMEOUT: 0. Deviations: DEV 26 (D16). Limitations: K-INF, K-QW (X7), K-SHR, K-EXP,
  K-TRC." The pre-run sentence's "may stop at its time limit" reads, per 6.3, "calls may be excluded by the analysis
  TIMEOUT (none were)"; the rest stands.
- **After the run (RP-300, 2026-12-12).** Use the register sentence: "E49 bounds each analysis call at 3600 s; a
  call that times out is counted and listed as an exclusion." None was excluded.


### E50 (MG-806) contrast, C05-R3

- Primary (REG:955): "One-turn repair success (document validates with no error and the AST outside the seeded span
  is unchanged), paired difference arm C minus arm B per diagnostic code (code-level means, so items of one code are
  not treated as independent), with code-cluster bootstrap 95% CI."
- Evidence: common files; item record per arm (information given); reachable code list.
- Fill: status ___; reachable codes ___ (fewer than 25 makes it not estimable); primary value (mean difference, CI, raw
  p) ___; items per arm ___; MDE ___; Holm-adjusted p `{pfam}` (family {fam}, m = {mfam}; step 1.7 check a) ___;
  `{p17}` (m = 17, round-level count only; step 1.7 check b) ___; deviation ids DEV 26 (D17) + new ___; class K-SHR,
  K-TRC; C/prod; R12-0.
- Template: "E50 (MG-806; contrast, C05-R3): {status}. Primary (repair success, C minus B, code level): {d} [{CI}], raw
  p {p} (exploratory, unadjusted), Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory), over {c} reachable
  codes ({i} items per arm). MDE at the achieved n: {mde}. Deviations: DEV 26 (D17){, new}. Limitations: K-SHR, K-TRC;
  mechanical repairer, never a model result (REV10 C)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes SCOPE, K-SHR, K-TRC. Direction call: No. Reason: all 3
  caveats are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E50 uses a mechanical
  repairer; the result is a mechanism result, never a model result."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete, self-check pass; RJ
  80fcf3c559eaf3dc outcome `support`. Reachable codes: 83 (at least 25 needed; RJ secondary.reachable_codes); 10
  unreachable, named (RJ secondary.unreachable). Primary: mean code-level difference C minus B 0.03614 [0.0, 0.10717]
  (code-cluster bootstrap); raw p 0.04162065205950783 (cluster_mean_t, one-sided) (RJ primary.estimate, .interval,
  .p_raw). Items per arm 1,308 over 83 codes (RJ primary.n_items, .n). MDE at the achieved n: d 0.51 (family level; RJ
  primary.mde). Holm `{pfam}` 0.0416207 (C05-R3, m = 1); `{p17}` 0.416207 (7.4). Threshold-adjacent (X12): yes, raw p
  0.0416; full value 0.04162065205950783. E39 labels this primary mixed (same-sign share 0.667, significant share 0.0;
  E39 RJ secondary.E50). Deviation ids: DEV 26 (D17); new: none.
- **Filled sentence:** "E50 (MG-806; contrast, C05-R3): complete. Primary (repair success, hint minus locator,
  code-level mean): 0.036 [0.0, 0.084] (rulings §190; the recorded interval [0.0, 0.107] was drawn around the mean
  over items), raw p 0.0416 (exploratory, unadjusted; full value 0.04162065), Holm-adjusted p
  0.0416 (family C05-R3, m = 1, exploratory), over 83 reachable codes, 1,308 items per arm.
  The whole difference comes from 3 of 83 codes; the registered falsifier is also met, and the registered check that
  the tree outside the span is unchanged was not measured. MDE at the achieved n: d
  0.51. Robustness label (E39): mixed. Deviations: DEV 26 (D17). Limitations: K-SHR, K-TRC; a mechanical repairer on
  the mock provider, not a live LLM." The pre-run disclosure sentence above stands as written.


### E51 (MG-808) check, no family

- Primary (REG:983): "Per rule: product precision and recall on the test split with Wilson 95% intervals; verdict
  `holds` when both lower bounds are >= 0.90."
- Evidence: common files; input hash per checker (product, reference, Python oracle); exposed-location list.
- Fill: status ___; per rule precision, recall, verdict ___; rules `undetermined` (under 200/200) ___; agreement on all
  vs non-exposed locations ___; deviation ids DEV 26 (D18); V2:15, 18, 19, 29 + new ___; class K-INF, K-SHR, K-EXP,
  K-TRC; C/con + sep reference; R12-DET.
- Template: "E51 (MG-808; check): {status}. Primary (per-rule precision and recall): {h} of 10 rules hold, {u}
  undetermined, {f} fail (table ref). Agreement on non-exposed locations: {a}. Deviations: DEV 26 (D18); V2:15, 18,
  19, 29{, new}. Limitations: K-INF, K-SHR, K-EXP, K-TRC; agreement is not accuracy (REV10 C)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes EVAL, K-TRC, K-SHR, SCOPE, K-EXP. Direction call:
  Unknown. Reason: caveat 2 [K-TRC] Unknown: the two known label defects can move precision or recall of their rules
  near the 0.90 bound. Sentence: "E51 reports agreement between product and reference checkers, which is not accuracy.
  Two known label defects and two planted agreement cases are not yet covered by tests (deviation 26, D18); the affected
  rules are named."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not estimable (complete, self-check pass;
  operator line rc 3, no bundle written); RJ 11c76f3a2759d7da outcome `not_estimable`, reason "control inside the
  passing range" for the permissive control on all 9 rules: vl.parallel_fifths, vl.parallel_octaves_unisons,
  vl.hidden_outer, vl.voice_crossing, vl.spacing_upper, vl.range, vl.unresolved_leading_tone, vl.unresolved_seventh,
  cad.type (RJ reason). Per-rule precision, recall and verdict: not graded (primary null); descriptive values beside
  it: reference precision and recall 1.0 for each of the 9 rules, three-way agreement share 1.0 on each, kappa 1.0 (RJ
  secondary.reference, .three_way_agreement, .kappa). Rules `undetermined` (under 200/200): not written in RJ (field
  open). Agreement on non-exposed locations: not written in RJ (field open). Coverage 4,335 observed, 57 voice_refused
  (RJ coverage). Product errors on songs: 419 (RJ secondary.disagreements). Deviation ids: DEV 26 (D18); V2:15, 18,
  19, 29; new: none.
- **Filled sentence:** "E51 (MG-808; check): was not estimable (the permissive control falls inside the passing range
  on all 9 rules, so no rule can be graded). Deviations: DEV 26 (D18); V2:15, 18, 19, 29. Limitations: K-INF, K-SHR,
  K-EXP, K-TRC." The pre-run disclosure sentence above stands as written.


### E52 (MG-809) contrast, C01-R4

- Primary (REG:1011): "Exact key accuracy (tonic and mode) of the notes_only mode (Krumhansl-Kessler) on the 240
  clear diatonic passages at 8 bars, with Wilson 95% interval and a seed-cluster bootstrap interval."
- Evidence: common files; estimator mode per run (`studio theory key` argv); passage manifest.
- Fill: status ___; primary value (accuracy, Wilson CI, raw p) ___; effective n of 240 passages ___; MDE ___;
  Holm-adjusted p `{pfam}` (family {fam}, m = {mfam}; step 1.7 check a) ___; `{p17}` (m = 17, round-level count only;
  step 1.7 check b) ___; deviation ids V2:13, 14, 15, 33 + new ___; class K-NR, K-EXP, K-SHR; C/con + sep reference;
  R12-DET.
- Template: "E52 (MG-809; contrast, C01-R4): {status}. Primary (notes_only key accuracy, clear class, 8 bars): {acc}
  [{Wilson CI}], raw p {p} (exploratory, unadjusted), Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory),
  {k} of {n} passages. MDE at the achieved n: {mde}. Deviations: V2:13, 14, 15, 33{, new}. Limitations: K-NR (tritone
  case and `as` arm not run), K-EXP, K-SHR."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes KEY, KEY3, K-NR, EVAL, K-EXP. Direction call: Unknown.
  Reason: caveat 1 [KEY] Unknown: clear passages are built to be tonal, but any undefined read on a C major passage
  scores correct with no evidence. Sentence: "E52 measures the notes-only estimator as shipped. When the input gives no
  key evidence it returns C major with `defined = false` (FB-068); such reads are counted and listed. Accuracy is
  reported by mode, since the estimator leans to the major reading on third-poor material (FB-029). The tritone case and
  the Albrecht-Shanahan arm were not run."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not run, attempted; reason
  "method_not_validated: cluster_bootstrap_ci below 12 clusters" (RJ 94e056d3e4c43527 outcome `not_run`; summary.json
  exit 7); a registered validity guard, no rerun (operator.log 11:32:37, rulings §38). Primary value: none. Effective
  n: 0 of 240 passages graded. Holm `{pfam}` 1 (C01-R4, m = 1); `{p17}` 1 (7.4). First attempt: folder E52,
  wrong_build; folder of record E52-r2 (7.5). Deviation ids: V2:13, 14, 15, 33; new: item 67.
- **Filled sentence:** "E52 (MG-809; contrast, C01-R4): was not run (method_not_validated: cluster bootstrap below 12
  clusters). It keeps p = 1 in its family Holm (C01-R4, m = 1). Deviations: V2:13, 14, 15, 33; item 67. Limitations: K-NR,
  K-EXP, K-SHR." The pre-run disclosure sentence above stands, read with the not-run status.
- **After the run (RP-300, 2026-12-12).** Deviation item 67 records this not-run: the registered guard found 10
  clusters and the method needs at least 12.


### E56 (MG-811) reanalysis, no family

- Primary (REG:1039): "Prompt-level R6-007 adherence pass rate per arm and the paired difference claude-tools minus
  claude-direct-mgl, intention-to-treat (a cell without an accepted plan scores 0), with the per-protocol version
  beside it."
- Evidence: common files; cells.jsonl seed check; `mgl_sha256` per plan; regenerated-corpus MANIFEST.
- Fill: status ___; pass rate per arm (ITT, PP) ___; paired difference ___; prompts present per provider ___; seeds
  present ___; tool-use count reported or disclosure line (RC1-3) ___; deviation ids DEV 22, 23, 25, 26 (D20); V2:58
  + new ___; class K-INF, K-COR, K-EXP, K-SHR, K-TRC; G/prod; R12-0.
- Label (slot F): exploratory association (paired difference), no test.
- Template: "E56 (MG-811; reanalysis): {status}. Primary (adherence pass rate, ITT): claude-direct-mgl {a},
  claude-tools {b}, difference {d} (PP {pp}), over {n} prompts per provider{; tool-call share in claude-tools cells:
  {t} (unregistered description, RC1-3) | ; tool-call share not reported}. Deviations: DEV 22, 23, 25, 26 (D20);
  V2:58{, new}. Limitations: K-INF, K-COR (X9), K-EXP, K-SHR, K-TRC; "tools" means offered, not used (REV10 G)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes TOOLS, KEY, R7F, SEED7, K-COR, K-EXP, K-TRC, K-SHR,
  K-INF. Direction call: Unknown. Reason: caveat 2 [KEY] Unknown: shared by both arms; a plan realised as thin or
  chromatic material on a C major prompt passes; caveat 3 [R7F] Unknown: same reason, for later tempo or metre; caveat 4
  [SEED7] Unknown: arms are averaged over different seeds; caveat 5 [K-COR] Unknown: a new sample may differ from the
  record. Sentence: "In E56 'claude-tools' means tools were offered; the share of cells that called a tool is reported
  beside the result as an unregistered description, or is not reported. The claude-tools arm covers seed 7 only.
  Adherence uses the product key verdict, which passes a C major target on empty or flat input (FB-068), and reads only
  the first tempo and metre. The data are the regenerated corpus, a new sample."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not estimable (complete, self-check pass);
  RJ 33b6fbf4a13e2ca7 outcome `not_estimable`, reason "recorded sources absent from this checkout (14); no cell is
  synthesised" (RJ reason). Primary: none (RJ primary null). Effective n: 0 prompts. Item 42 field: status
  not_estimable (whole entry); coverage table RJ coverage (14 recorded sources, each present false). Operator note:
  contract item 4 (X38 MANIFEST check) not applicable for RC1 (item 42). Deviation ids: DEV 22, 23, 25, 26 (D20);
  V2:58; new: item 42. Report in slot H, not slot F.
- **Filled sentence:** "E56 (MG-811; reanalysis): was not estimable (recorded sources absent from this checkout, 14 of
  14). E56 ran as frozen, without the regenerated corpus (deviation 42); the whole entry reads the recorded corpus and
  was not_estimable (coverage in result.json). Deviations: DEV 22, 23, 25, 26 (D20); V2:58; item 42. Limitations:
  K-INF, K-EXP, K-SHR, K-TRC."
- **Disclosure sentence (6.2):** the pre-run sentence above describes the regenerated corpus; for RC1 it reads: "E56
  ran as frozen, without the regenerated corpus (deviation 42); it was not_estimable as a whole (recorded sources
  absent; coverage in result.json). No figure is reported from RC1."


### E57 (MG-812) reanalysis, no family

- Primary (REG:1067): "Prompt-level realised-key satisfaction of claude-direct-mgl and of P-hint at seed 2026,
  intention-to-treat (a cell without an accepted plan counts as not satisfied), with the discordant counts b and c
  beside the X8 counts."
- Evidence: common files; hint field per arm record; cells.jsonl seed check.
- Fill: status ___; satisfaction per arm (ITT) ___; b, c ___; prompts at seed 2026 per provider ___; claude-tools seed
  2026 cells (none expected per DEV 25) ___; deviation ids DEV 22, 23, 25, 26 (D21); V2:36, V2:58 + new ___; class
  K-INF, K-COR, K-EXP, K-SHR, K-NR, K-TRC; G/prod; R12-0.
- Label (slot F): exploratory association (two arms, discordant counts), no test.
- Template: "E57 (MG-812; reanalysis): {status}. Primary (realised-key satisfaction, seed 2026, ITT):
  claude-direct-mgl {a}, P-hint {b}; discordant b = {b}, c = {c}, over {n} prompts. Deviations: DEV 22, 23, 25, 26
  (D21); V2:36, V2:58{, new}. Limitations: K-INF, K-COR, K-EXP, K-SHR, K-NR (genre not estimable for LLM arms),
  K-TRC."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes KEY, KEY3, MODE, SEED7, TOOLS, K-NR, K-COR, K-TRC, SCOPE,
  K-INF. Direction call: Unknown. Reason: caveat 1 [KEY] Unknown: shared by both primary arms; caveat 2 [KEY3] Unknown:
  moves the discordant counts if mode misses differ by arm; caveat 7 [K-COR] Unknown: new sample. Sentence: "E57 scores
  the realised key with the product's notes-only estimate. It passes a C major target on empty or flat input (FB-068)
  and leans to the major mode on third-poor material, which can overcount mode misses (FB-029). The A1 and A2
  secondaries carry a known realisation miss: P001's D minor plan sounds a raised third (FB-028). The claude-tools arm
  has no seed-2026 cells. The data are the regenerated corpus."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not estimable (complete, self-check pass);
  RJ 40bf048733f90bc6 outcome `not_estimable`, reason "recorded sources absent from this checkout (14); no cell is
  synthesised" (RJ reason). Primary: none (RJ primary null). Effective n: 0 prompts. Item 42 field: status
  not_estimable (whole entry); coverage table RJ coverage (14 recorded sources, each present false). Operator note:
  contract item 4 (X38 MANIFEST check) not applicable for RC1 (item 42). Deviation ids: DEV 22, 23, 25, 26 (D21);
  V2:36, V2:58; new: item 42. Report in slot H, not slot F.
- **Filled sentence:** "E57 (MG-812; reanalysis): was not estimable (recorded sources absent from this checkout, 14 of
  14). E57 ran as frozen, without the regenerated corpus (deviation 42); the whole entry reads the recorded corpus and
  was not_estimable (coverage in result.json). Deviations: DEV 22, 23, 25, 26 (D21); V2:36, V2:58; item 42.
  Limitations: K-INF, K-EXP, K-SHR, K-NR, K-TRC."
- **Disclosure sentence (6.2):** the pre-run sentence above describes the regenerated corpus; for RC1 it reads: "E57
  ran as frozen, without the regenerated corpus (deviation 42); it was not_estimable as a whole (recorded sources
  absent; coverage in result.json). No figure is reported from RC1."


### E58 (MG-813) reanalysis, no family

- Primary (REG:1095): "Count of unexplained mismatches (accepted plans whose evidence-build realisation differs from
  the recorded midi_sha256 for no listed cause), beside the mismatch count per listed cause."
- Evidence: common files; recompile record per plan; the frozen cause list (a)-(d).
- Fill: status ___; unexplained mismatches ___; per-cause counts ___; accepted plans in the regenerated corpus (not
  183) ___; deviation ids DEV 22, 23, 25, 26 (D22); V2:58 + new ___; class K-INF, K-COR, K-EXP, K-SHR, K-TRC; G/ext;
  R12-0.
- Label (slot F): observed.
- Template: "E58 (MG-813; reanalysis): {status}. Primary (unexplained mismatches): {u} of {n} accepted plans
  (causes: a {a}, b {b}, c {c}, d {d}). Deviations: DEV 22, 23, 25, 26 (D22); V2:58{, new}. Limitations: K-INF,
  K-COR (n is not the 183 of X8), K-EXP, K-SHR, K-TRC."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-COR, SCOPE, SEED7, K-EXP, K-TRC, K-INF. Direction call:
  Unknown. Reason: caveat 2 [SCOPE] Unknown: a shorter build distance can lower the mismatch count; not comparable with
  X8. Sentence: "E58 recompiles the accepted plans of the regenerated corpus, not X8's 183. Those plans were made on
  builds later than X8's, so the build distance differs and the count is not comparable with X8."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not estimable (complete, self-check pass);
  RJ 10d66f7701aa68e2 outcome `not_estimable`, reason "recorded sources absent from this checkout (14); no cell is
  synthesised" (RJ reason). Primary: none (RJ primary null). Effective n: 0 prompts. Item 42 field: status
  not_estimable (whole entry); coverage table RJ coverage (14 recorded sources, each present false). Operator note:
  contract item 4 (X38 MANIFEST check) not applicable for RC1 (item 42). Deviation ids: DEV 22, 23, 25, 26 (D22);
  V2:58; new: item 42. Report in slot H, not slot F.
- **Filled sentence:** "E58 (MG-813; reanalysis): was not estimable (recorded sources absent from this checkout, 14 of
  14). E58 ran as frozen, without the regenerated corpus (deviation 42); the whole entry reads the recorded corpus and
  was not_estimable (coverage in result.json). Deviations: DEV 22, 23, 25, 26 (D22); V2:58; item 42. Limitations:
  K-INF, K-EXP, K-SHR, K-TRC."
- **Disclosure sentence (6.2):** the pre-run sentence above describes the regenerated corpus; for RC1 it reads: "E58
  ran as frozen, without the regenerated corpus (deviation 42); it was not_estimable as a whole (recorded sources
  absent; coverage in result.json). No figure is reported from RC1."


### E59 (MG-815) contrast, C13-R1

- Primary (REG:1123): "Composite AUC separating the R6-004 songs from each trivial generator in the composite's
  claimed direction, tested against 0.75 (a composite that ranks a trivial control above a real song more than 1 time
  in 4 does not pass); one p per primary by intersection-union: the primary p is the largest of the three one-sided
  bootstrap p values, so support requires AUC above 0.75 against every generator."
- Evidence: common files; control generator seed; SMF import path record; list of metrics unknown after import.
- Fill: status ___; AUC per generator (3) ___; primary raw p (largest of three) ___; guard check computed (yes/no) ___;
  agrees (yes/no) ___; effective n 24 songs vs 72 controls per generator ___; metrics not estimable after import ___;
  MDE ___; Holm-adjusted p `{pfam}` (family {fam}, m = {mfam}; m = 2 for C13-R1 with E43; step 1.7 check a) ___;
  `{p17}` (m = 17, round-level count only; step 1.7 check b) ___; deviation ids DEV 23; V2:39, V2:51 + new ___; class
  K-SHR, K-NR, K-COR; F/prod; R12-MV, R12-FMT.
- Template: "E59 (MG-815; contrast, C13-R1): {status}. Primary (composite AUC vs each trivial generator, against 0.75):
  constant {a1}, arpeggio {a2}, random {a3}; primary raw p {p} (largest of three; exploratory, unadjusted),
  Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory), {s} songs vs {c} controls per generator. MDE at the
  achieved n: {mde}. Deviations: DEV 23; V2:39, V2:51{, new}. Limitations: K-SHR, K-NR ({u} metrics not estimable after
  SMF import), K-COR; format loss (REV12 section 3). Guard check computed: {yes/no}; agrees: {yes/no}."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes CW-SMF, CW-LOOP, DEF, SYNC0, MAP, GAME, CF, NOPORT, K-NR,
  K-COR, SCOPE. Direction call: Yes. Reason: caveat 1 [CW-SMF] Yes: the primary compares quantities built from different
  weight sets; caveat 2 [CW-LOOP] Yes: the controls are the trivial material the surviving metrics reward, which can
  move the AUC either side of 0.75; caveat 3 [DEF] Yes: a weight-2 default of 0.5 pulls songs toward the middle, and
  one-track controls get the role maximum; also Unknown: caveat 5 [MAP] Unknown: depends on which key each imported file
  carries; caveat 12 [DEF] Unknown: only for items with no known metric; such an item scores 0, not undefined. Sentence:
  "E59 scores songs and controls after one SMF import. On that route the weight-profile composite C_W renormalises over
  the metrics that stay known, so items with and without section markers can be scored on different weight sets. On
  constructed fixtures a struck chord scores 0.80 and an arpeggio loop 0.75. energy_arc_fit reads a known 0.5 on
  imported songs, a single track gets role_separation 1.0, and the default progressive_trance profile gives syncopation
  zero weight. This composite is not E09's fitness composite, and none of its metrics has an independent port."
- Interpretation guard (pre-run, direction call Yes): the result may not be read as a direction claim (AUC above or
  below 0.75 against a generator) unless the common-weight-set sensitivity check agrees: the AUCs recomputed on the
  weight set known for both songs and controls, with the known-default values (energy_arc_fit 0.5 after import,
  role_separation 1.0 on one track, C_W 0.0 at coverage 0) treated as unknown, fall on the same side of 0.75 for every
  generator. If that check is not computed, report the AUCs with no direction reading.
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete, self-check pass; RJ
  31b0218d15445c26 outcome `contrary`, reason "a trivial generator outranks the songs on the composite: chord,
  arpeggio". AUC per generator: chord 0.0 [0.0, 0.0], arpeggio 0.0 [0.0, 0.0], random 0.869 [0.740, 0.975] (RJ
  primary.by_generator.<g>.auc, .interval). Primary raw p 1.0 (largest of three; RJ primary.p_raw). Guard check
  computed: no (RJ holds no common-weight-set sensitivity field); agrees: not applicable; so no direction reading.
  Effective n: 24 songs vs 72 controls per generator (RJ by_generator.<g>.n_ref, .n_ctrl). Metrics not estimable after
  import: harmony.chord_tone_ratio (96 per generator), tension.curve_correlation (96), longform.energy_arc_fit (72),
  interval.gap_fill (75, chord only) (RJ secondary.headline_not_estimable). Prompt clusters present: none (RJ
  secondary.prompt_clusters). MDE at the achieved n: 0.9 as written (RJ primary.mde). Holm `{pfam}` 1 (C13-R1, m = 2,
  with E43 at p = 1); `{p17}` 1 (7.4). Item 42 field: recorded-plan secondaries status not_estimable; reason "recorded
  sources absent from this checkout (14); no cell is synthesised" (RJ secondary.recorded). Deviation ids: DEV 23;
  V2:39, V2:51; new: item 42.
- **Filled sentence:** "E59 (MG-815; contrast, C13-R1): complete. Primary (composite AUC over each trivial generator):
  chord 0.0, arpeggio 0.0, random 0.87; entry raw p 1.0 (largest of three; exploratory, unadjusted), Holm-adjusted p
  1.0 (family C13-R1, m = 2, exploratory), effective n 24 songs vs 72 controls per generator (4 metrics not estimable
  after import). Guard check computed: no; agrees: not applicable; no direction reading. Deviations: DEV 23; V2:39,
  V2:51; item 42. Limitations: K-SHR, K-NR. E59 ran as frozen, without the regenerated corpus (deviation 42); its
  recorded-plan secondaries were not_estimable (recorded sources absent; coverage in result.json)." The pre-run
  disclosure sentence above stands as written.
- **After the run (RP-300, 2026-12-12).** Guard check not computed in this run; no direction is read from this
  result.


### E60 (MG-816) by_construction, no family

- Primary (REG:1151): "Refusal rate on stale-but-non-conflicting cases (documented property 1.0; any commit is a
  deviation from the design and is reported as a defect)."
- Evidence: common files; `cases.json` (class per case); class-order seed.
- Fill: status ___; primary value (refusal rate; commits as defects) ___; effective n of 120 cases in 8 workspaces
  ___; deviation ids DEV 15 (background) + new ___; class K-INF; D/prod; R12-0.
- Template: "E60 (MG-816; by_construction): {status}. Primary (refusal rate, stale-but-non-conflicting): {r} ({k}
  of {n}; {d} commits reported as defects). Deviations: DEV 15{, new}. Limitations: K-INF; 1.0 is a design property,
  not a measured false-refusal rate (REG:1148)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-INF, SCOPE. Direction call: No. Reason: all 2 caveats
  are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "The documented design value of E60's
  refusal rate is 1.0; the measured rate is reported beside it. Cases run in sequence inside 8 workspaces; the
  workspace-level bound is given beside the case-level one."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete (self-check: interval rule not
  applicable to check/census weights, §173); RJ b06b736adadfe913 outcome `support`. Primary: refusal rate 1.0 on
  stale-but-non-conflicting cases, 40 refused of 40; commits as defects 0 (RJ primary.estimate, .refused, .n_units).
  Effective n: 120 cases in 8 workspaces (5 control, 5 stale_conflict, 5 stale_disjoint each); control commits 40 of
  40 (RJ secondary.cases, .per_workspace, .control_commit). Deviation ids: DEV 15 (background); new: §173 tool note.
- **Filled sentence:** "E60 (MG-816; by_construction): complete (self-check: interval rule not applicable to
  check/census weights, §173). Primary (refusal rate, stale-but-non-conflicting): 1.0 (40 of 40; 0 commits reported as
  defects), 120 cases in 8 workspaces. Deviations: DEV 15. Limitations: K-INF; 1.0 is a design property, not a
  measured false-refusal rate (REG:1148)." The pre-run disclosure sentence above stands as written.
- **After the run (RP-300, 2026-12-12).** The run is over, so the register sentence is used in place of the neutral
  pre-run wording (rc1-fill-fixes.md).


### E63 (MG-817) contrast, C01-R3

- Primary (REG:1179): "Non-inferiority of held-out coverage: prompt-level text-stated attribute satisfaction of
  P-text on the 40 held-out prompts minus the E57 tuning rate (P-text on the 30 tuning prompts, scored on the same
  text-only attribute set), margin -0.15."
- Evidence: the PM run list for the window; the run notes (item-4 sentence). No run folder is expected.
- Pre-run declaration (REV11, MAT:85): not run, holdout sealed (owner OD-R8-1). Confirm from the run list.
- Fill: status ___; reason code ___; deviation ids none entry-specific + new ___; class K-HLD, K-SHR; H; R12-0.
- Label (slot E): not run / not estimable.
- Template: "E63 (MG-817; contrast, C01-R3): {status}: {reason}. It keeps p = 1 in its family Holm ({fam}, m = {mfam}).
  Deviations: {new or none}. Limitations: K-HLD (X8)."
- Checks: hash, custody and FZ-06 do not apply. Check instead that no E-63 run folder exists in the run list.
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-HLD, K-SHR, KEY, R7F. Direction call: No. Reason: all 4
  caveats are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E63 is registered not_run
  because the holdout stays sealed (OD-R8-1); the status is confirmed from the run list. A not-run entry keeps p = 1 in
  the Holm family. A later run would inherit the key-verdict caveat (FB-068)."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: not run, never started; reason code
  `not_run: holdout_sealed` (owner OD-R8-1; rulings §174(4)). Confirmed from the run list: no E63 folder or operator
  line in rc1/offline; operator.log 04:56 "E43 E63 not staged (holdout sealed)"; E39's RJ lists E63 as not_run "no
  recorded run". No holdout path was opened, listed or hashed. Holm `{pfam}` 1 (C01-R3, m = 1); `{p17}` 1 (7.4).
  Deviation ids: none entry-specific; new: none.
- **Filled sentence:** "E63 (MG-817; contrast, C01-R3): was not run (not_run: holdout_sealed). It keeps p = 1 in its
  family Holm (C01-R3, m = 1). Deviations: none. Limitations: K-HLD (X8)." The pre-run disclosure sentence above
  stands as written.
- **After the run (RP-300, 2026-12-12).** The run is over, so the register sentence is used in place of the neutral
  pre-run wording (rc1-fill-fixes.md).


### E64 (MG-818) check, no family

- Primary (REG:1207): "Count of registry metrics whose value moves under the null control on any song (invariant:
  0)."
- Evidence: common files; perturbation and strength per item; the named format-loss metric list.
- Fill: status ___; primary value (count) ___; format-loss metrics named apart ___; effective n of 24 songs x 10 cells
  ___; deviation ids V2:40 + new ___; class K-INF, K-SHR, K-EXP; F/prod; R12-MV, R12-FMT.
- Template: "E64 (MG-818; check): {status}. Primary (metrics moving under the null control): {k} (format-loss
  metrics named apart: {f}), over {n} songs. Deviations: V2:40{, new}. Limitations: K-INF, K-SHR, K-EXP; keep moves
  and format loss in separate lists (REV12 section 6)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes FMT, DEF, K-EXP, K-INF. Direction call: Unknown. Reason:
  caveat 2 [DEF] Unknown: a known-to-unknown rule does not catch them; whether they count as moves depends on the frozen
  format-loss list; caveat 3 [FMT] Unknown: modal songs only; caveat 4 [FMT] Unknown: songs whose roles change only;
  caveat 5 [FMT] Unknown: songs with overlaps only. Sentence: "E64 sets the first plan-to-SMF crossing apart as format
  loss. Some metrics do not become unknown on that crossing: planned energy and tension return as a default 0.5, modal
  keys are approximated, roles are re-inferred and overlaps are resolved. Each such metric is named in the format-loss
  list or as a move, never in both."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete (self-check: interval rule not
  applicable to check/census weights, §173); RJ 3d1f30a512d06352 outcome `contrary`, reason "39 metric(s) violate the
  null control" (RJ reason). Primary: 39 registry metrics move under the null control on at least one song (invariant
  0), each named in RJ primary.invalid_until_fixed with its crossings in primary.moved_metrics. Format-loss metrics
  named apart: 29 (RJ secondary.format_loss, under the rule in secondary.format_loss_rule); the writer moved none (RJ
  secondary.writer_moved). Effective n: 24 songs x 10 cells, 240 observed (RJ coverage). Deviation ids: V2:40; new:
  §173 tool note. Research reviews this contrary result with the others (§173(2)).
- **Filled sentence:** "E64 (MG-818; check): complete (self-check: interval rule not applicable to check/census
  weights, §173). Primary (registry metrics moved by the null control): 39 (format-loss metrics named apart: 29), over
  24 songs. Deviations: V2:40. Limitations: K-INF, K-SHR, K-EXP; keep moves and format loss in separate lists (REV12
  section 6)." The pre-run disclosure sentence above stands as written.


### E65 (MG-819) check, no family

- Primary (REG:1235): "Count of realisations that silently used a preset other than the requested one (invariant:
  0)."
- Evidence: common files; preset read back from each realisation record.
- Fill: status ___; primary value (count) ___; effective n of 23 presets x 24 briefs ___; deviation ids none + new
  ___; class K-INF; F/prod; R12-0.
- Template: "E65 (MG-819; check): {status}. Primary (silent preset substitutions): {k} of {n} realisations.
  Deviations: {new or none}. Limitations: K-INF; one seed per preset and brief (REG:1232)."
- Disclosures (pre-run; from rc1-disclosure-register.md section 2, paste beside the template sentence; the common
  caveats of register section 1.1 apply as well): caveat codes K-INF, SCOPE, EVAL. Direction call: No. Reason: all 4
  caveats are rated No (scope, reporting rule, shrink or not-run status only). Sentence: "E65 uses one seed per preset
  and brief. It reads the preset from each realisation record; adherence is scored by product code."
- **Filled (XC-14, 2026-12-12; sources and checks in section 7).** Status: complete (self-check: interval rule not
  applicable to check/census weights, §173); RJ f189a448b9bf3513 outcome `support`. Primary: 0 silent fallbacks over
  1,344 cells (RJ primary.estimate, .n_cells, .silent_cells); announced fallbacks 0 (RJ secondary.announced_total).
  Effective n: 1,344 cells = 56 non-default presets x 24 briefs; RJ secondary.deviation reads "56 non-default presets
  in this build (E65 states 23)" (7.7 item 1). Deviation ids: none; new: the run's own note on the preset count; §173
  tool note.
- **Filled sentence:** "E65 (MG-819; check): complete (self-check: interval rule not applicable to check/census
  weights, §173). Primary (realisations that silently used another preset): 0 over 1,344 cells (56 presets x 24
  briefs; the entry states 23 presets). Deviations: none registered; the preset count differs from the entry text.
  Limitations: K-INF; one seed per preset and brief (REG:1232)." The pre-run disclosure sentence above stands as
  written.
- **After the run (RP-300, 2026-12-12).** Narrow claim: no preset request was reported as replaced by another
  preset, as the program itself reports it. Only 5 of 57 presets have any adherence pass.


## 3. Count check

Offline sheets above: 42 (E01-E11 without E12, E13-E15, E17, E26, E29, E31, E32, E34-E36, E39, E41-E44, E46-E52,
E56-E60, E63-E65). This matches REV11's master register.

## 4. Sheets for the paid work (not registered Round 6 entries)

### RP-031 stage 1 (exploratory pilot, research share 40 USD)

- Family: REV10 family I; no Holm family; outside the 17 primaries; descriptive only.
- Registered primary (rp031-protocol.md section 5, item 3; no single primary line, outcomes are descriptive): "Brief
  adherence: the share of the brief's non-null attribute verdicts (key tonic, mode, tempo, metre, genre) met on the
  realised song."
- Evidence (MidiGenesis-out, names only): `runs/rp031/<utc>/`; stage 1 lines `O/...` with `04-c-P001`..`P006`;
  per line `result.json`, the redacted wire log, the checkpoint file, `index.csv`; the spend ledger (`RV spend-total`);
  the operator log; the keep-copy index (`model_id`). In this repo: RPT sections 3 and 4 (hashes and paths only).
- Fill: status ___; briefs complete (all three arms) of 6 ___; partial briefs listed ___; adherence median and range
  per arm (A, B, C; R reference) ___; ITT and PP ___; cost per cell ___; failed / uncertain / refused cells ___;
  deviation ids DEV 32, 33, 34, 35 + new ___; class X1, X5, X6; I/prod; arm order not rotated (C last).
- Template: "RP-031 (stage 1; exploratory, descriptive): {status}. Brief adherence (median, range; ITT): A {a}, B
  {b}, C {c}; R reference {r}; over {n} complete briefs of 6 ({p} partial, listed). Cost per cell: {cost}. Deviations:
  DEV 32, 33, 34, 35{, new}. Limitations: X1, X5, X6; adherence scored by product code with no negative control
  (REV10 I); arm C always last; one sample per cell."
- Checks: section 1.3 items 1 and 2 on each run folder in MidiGenesis-out; item 3 as C2 on every line (requested and
  served ids `claude-opus-5-5`, `--effort medium`, `--timeout 600`). Also: no resend of an uncertain request; rollover
  announced; no fallback.
- **Filled (RP-300, 2026-12-12).** Status: ended clean. Briefs complete: 6 of 6; partial: none. Plans accepted: A 5
  of 6, B 0 of 6, C 6 of 6, D 17 of 60; 0 uncertain; 2 attempts refused before anything was sent. 228 requests,
  9.235848 USD. Cost per cell is in rp031-report-v2.md section 7, over all 30 briefs. Sources: experiments.md
  section 6.3; record-trace-rp031.tsv.
- Adherence is not given for stage 1 alone. The supplement protocol (section 4) reads only cost and validity at
  stage 1; the six briefs are part of the 30 below. Deviations: DEV 32 to 35, 68 (arm R).
- **Filled sentence:** "RP-031 (stage 1; exploratory, descriptive): ended clean, 6 of 6 briefs complete. Accepted
  plans: A 5 of 6, B 0 of 6, C 6 of 6, D 17 of 60. Cost 9.24 USD. Its six briefs are scored with the 30 of stage 2.
  Deviations: DEV 32 to 35, 68. Limitations: X1, X5, X6; adherence scored by product code with no negative control
  (REV10 I); arm C always ran after A, B and D."

### Paid evidence supplement (stage 2, research Evidence 500 share)

- Family: REV10 family I; own Holm family m = 3 (C vs A, C vs B, C vs D), reported as exploratory (RPT section 1);
  outside the 17 primaries.
- Registered primary (paid-supplement-draft.md section 2): "Brief adherence: the share of the brief's non-null
  attribute verdicts met on the realised notes, by the E63 rule (`prompt_attributes.json` rule and version)."
- Evidence (MidiGenesis-out, names only): `runs/<run-id>/`; lines `O2/b5-ab`, `O2/b5-d`, `O2/c-P007`..`c-P030`,
  `O2/c2-P001`..`c2-P030`, `O2/var-a`; per line `result.json`, redacted wire log, checkpoint, `index.csv` (brief, arm,
  candidate, seed, model id, cost); arm D `pool.json` and rank output; the spend ledger; the operator log. In this
  repo: RPT sections 3-5.
- Fill: status ___; briefs with all arms of 30 ___; per arm adherence (ITT, PP) ___; HL shift, CI and raw p for C vs
  A, C vs B, C vs D ___; Holm decisions ___; arm B share of cells with at least one tool call ___; arm D median USD per
  brief vs C ___; failed / uncertain / refused / not-started cells ___; deviation ids DEV 32, 33, 34, 35 + new ___;
  class X1, X5, X6; I/prod; tuning prompts are the development set.
- Template: "Paid supplement (stage 2; registered family m = 3, reported as exploratory): {status}. Brief adherence
  (ITT): A {a}, B {b}, C {c}, D {d}; R {r}. C vs A {hl1} [{ci1}] raw p {p1}; C vs B {hl2} [{ci2}] raw p {p2}; C vs D
  {hl3} [{ci3}] raw p {p3} (one-sided; exploratory, unadjusted); Holm-adjusted (m = 3, exploratory): {decisions}.
  Effective n {n} of 30 briefs ({f} failed, {u} uncertain, {s} not started). Deviations: DEV 32, 33, 34, 35{, new}.
  Limitations: X1, X5, X6; product evaluator, no adherence control, development prompts (REV10 I); arm B tool use
  {share} (offered vs used; RPT T1 tool-call column)."
- Checks: as for RP-031, plus: arm D selection ran before any adherence was computed (RPT step 6); the ranker argv
  names no verdict file; the 5 engine seeds were recorded before adherence (RPT section 2, TODO row).
- **Filled (RP-300, 2026-12-12; values from rp031-report-v2.md section 6 and the stored tables folder, rulings
  §200).** Status: ended clean. Briefs with all arms: 30 of 30. Median adherence, all briefs (failed cells 0): A
  0.000, B 0.000, C 1.000, D 1.000; arm R 1.000 at one seed, context only. Cells with a song only: A 1.000 (13), B
  none, C 1.000 (28), D 1.000 (23). Failed cells: A 17, B 30, C 2, D 7; uncertain 0; not started 0.
- Shifts, C minus the other arm: A 0.500 [0.100, 0.500], raw p 0.0003, Holm 0.0006; B 1.000 [0.600, 1.000], raw p
  below 0.0001, Holm below 0.0001; D 0.000 [0.000, 0.500], raw p 0.1172, Holm 0.1172. Where both arms have a value,
  the shift is 0.000 for A (11 briefs) and D (22). Arm B called a tool in 30 of 30 cells. Median cost per brief: C
  0.579 USD, D 0.682 USD.
- Checks: the arm D ranking ran at 14:34 EST, before the first score at 14:40; its commands name no verdict file;
  engine seeds 1 to 5 were fixed at 15883d90a, before any score. Deviations: DEV 32 to 35, 68. Every file matches
  its stored hash (record-trace-rp031.tsv).
- **Filled sentence:** "Paid supplement (stage 2; registered family m = 3, reported as exploratory): ended clean, 30
  of 30 briefs. Median brief adherence with failed cells at 0: A 0.000, B 0.000, C 1.000, D 1.000; R 1.000
  (context). C against A: 0.500 [0.100, 0.500], Holm p 0.0006. C against B: 1.000 [0.600, 1.000], Holm p below
  0.0001, only because B failed in all 30 cells. C against D: 0.000 [0.000, 0.500], Holm p 0.117, no difference
  shown. Where both arms have a value the shift is 0 against A (11 briefs) and D (22), so the difference to A comes
  from failed plans. Deviations: DEV 32 to 35, 68. Limitations: X1, X5, X6; arm C ran after A, B and D in every
  block; product evaluator, no adherence control, development prompts; arm B measures its limit of two tool turns."

## 5. Not done here

- No register cell, registry entry, protocol, deviation log or report was edited.
- No value, outcome or effective n was written or predicted.
- No run folder, holdout path or private repository was opened, listed or searched.

## 6. Closeout update (2026-12-09, late evening): fields for the added limitations

Added with the closeout update of `rev11-limitations-register.md` (ids X1-X15 and L01-L69 there). Written before any
RC1 outcome was read; no value is filled or predicted. Every field below is filled only from a verified file, after
the checks of section 1.3. Where a sheet above and this section differ, this section wins; where this section and a
source differ, the source wins. Sources: `rc1-disclosure-register.md` (DREG), `docs/lab/paper/deviations.md` items
36-41 (DEV) and item 42 (main 74acb434b, line 257; DEV42), `trackA-commands.md` (TAC),
`rev13-reproduction-plan.md` (RP13).

### 6.1 Fields added to every offline sheet that ran (the 40 entries; not E43, E63)

- root_head in the run manifest (L41; expected 3b30d4a9b, DREG:436-442) ___
- record hashes logged before the entry, CRLF (053d6c96...) and LF (43dd397e...) (L42; DREG:447-452) ___
- me2.sh sha256 ___; per-invocation hash lines: count ___; all equal to the cddd8b152 values (yes/no) ___ (L46;
  DREG:392-395)
- first-attempt folder and refusal code ___; folder of record ___ (L43; only E03, E04, E08, E15, E17, E31, E32 and
  E52; E15 has two refusals and the folder of record E15-r3; DREG:414-415, :442)
- concurrent paid line (name or "none") and active agent count, from the operator line ___ (L48; DREG:306-307)
- quiet window intact (yes/no; the break, if any) ___ (X7, L48; E06, E29, E41, E46 and E49 only)
- section 1.3 check 3 (FZ-06) passed (yes/no) ___ (X11)
- contrast and interval sheets only: threshold-adjacent value and its higher-precision value, or "none" ___ (X12)

Paste beside the entry's template sentence, once the fields confirm it, DREG disclosure line 5 (DREG:436-442) and its
CRLF addition (DREG:447-452). For the eight refused entries, also DREG disclosure lines 2 and 3 (DREG:414-417).

Counting (research reading, reversible): a refused first attempt that was rerun is listed in slot C as "refused
before execution, rerun", with its folder and code. The entry's status and its section 1.1a counts come from the run
of record, so each entry counts once.

### 6.2 Item 42: entries run without the regenerated corpus (L44, L45)

DEV42: the frozen build reads recorded sources only through `scripts/experiments/corpus_sources.json`, which names
the lost originals; it has no route to the X38 corpus. The parts below are expected to be not_estimable with a
coverage table. Confirm each status from the result file; do not assume it.

| Sheet | Part that reads the recorded corpus | Fields |
|---|---|---|
| E02 | strata S1 and S2 | "S1, S2 status ___; reason ___; coverage table ___" |
| E04 | the regenerated-LLM negative source | "negative source status ___; reason ___; coverage table ___" |
| E07 | the secondary on recorded plans | "secondary status ___; reason ___; coverage table ___" |
| E13 | the whole entry | "status ___; reason ___; coverage table ___" (slot H) |
| E29 | the recorded-plan stratum | "stratum status ___; reason ___; coverage table ___" |
| E44 | the recorded-plan rows | "recorded-plan rows status ___; reason ___; coverage table ___" |
| E48 | stage 2, the stored arm (not runnable at 3190b5597: moved import; the rebuilt stored manifest was never made) | "stored arm status ___; reason ___" |
| E56 | the whole entry | "status ___; reason ___; coverage table ___" (slot H, not slot F) |
| E57 | the whole entry | "status ___; reason ___; coverage table ___" (slot H, not slot F) |
| E58 | the whole entry | "status ___; reason ___; coverage table ___" (slot H, not slot F) |
| E59 | the recorded-plan secondaries | "secondaries status ___; reason ___; coverage table ___" |

In these 11 sheets, "regenerated corpus", "K-COR (X9)", "Stage 2 on regenerated MG-642 items" and "Stage 2 on {m}
regenerated items" describe the registration, not what ran. Write instead: "{Entry} ran as frozen, without the
regenerated corpus (deviation 42); its recorded-corpus part was {status} ({reason}; coverage {table ref})."

### 6.3 E41 and E49: there is no `--max-seconds` at 3190b5597 (X7)

The frozen code has no `--max-seconds` option (TAC:450-453). E41 and E49 bound each call with the analysis TIMEOUT
(3600 s; `tools/evidence/entries/e41.cpp:62` and `e49.cpp:84` at 3190b5597) and record a slow call as an exclusion.
The E41 and E49 sheets and the status table of section 1.1 now name that guard. Field (both sheets): "calls excluded
by the analysis TIMEOUT ___".

### 6.4 Fields added to the two paid sheets (RP-031 stage 1; paid supplement)

- binary provenance basis (L46; DREG:386-391): rv.sh sha256 db1bc9f5...3633, fixed bin-root path; bin-root checks at
  17:32:11 (manifest), 20:11:17 (executable), 21:03:40 (46/46); stage 2 close re-hash (time, result) ___
- run-notes file and line form that record `--timeout 600` for each paid line (L59; TAC:653, open item O5) ___

Paste DREG disclosure line 1 (DREG:386-391) beside the RP-031 and paid-supplement sentences.

### 6.5 New sheet: RC1 exploratory supplement R-1 to R-6 (item 36)

- Family: none. Exploratory, reported apart from the registered cells, never pooled into a registered estimate
  (DEV:239). Protocol: `rc1-supplement-spend-plan.md` at 943095e2f (sha256 0802454d...).
- Evidence (MidiGenesis-out, names only): the block run folders; per line `result.json`, the redacted wire log,
  `index.csv`; the spend ledger; the operator log; the rv2.sh hash log.
- Fill: status per block (R-1 to R-6) ___; cells planned, attempted, completed, valid, failed, skipped per block ___;
  cost per block ___; rv2.sh sha256 ___; MidiGenesis-out commit ___; per-invocation hash lines all equal to the
  cddd8b152 values (yes/no) ___; block-end 46-file re-hash ___; C2 model-id check passed ___; deviation ids DEV 32-36
  + new ___; class X1, X5, X6; I/prod.
- Template: "RC1 exploratory supplement (R-1 to R-6; exploratory, not registered, never pooled): {status per block}.
  {cells} cells over {blocks} blocks; cost {cost}. Deviations: DEV 32-36{, new}. Limitations: X1, X5, X6; binary
  hashed before every call through rv2.sh (sha256 {x})."
- Checks: as for RP-031 (section 4), plus the rv2.sh log check.
- **Filled (RP-300, 2026-12-12; from experiments.md section 6.5).** All six blocks ended clean; 285 of 285 units
  done, 0 not started. Units with an accepted plan: R-1 0 of 90; R-2 23 of 60 (low 6, high 17); R-3 29 of 30; R-4 49
  of 60 (low 19, high 30); R-5 20 of 30 briefs (43 of 300 plans); R-6 14 of 15. Cost 8.584376, 6.619792, 16.867320,
  28.353344, 20.195320 and 8.354504, together 88.974656 USD. rv2.sh sha256 a7d15e0c...; MidiGenesis-out commit
  dcb10585; 118 hash lines, all equal to the expected value. The 46-file check is logged at the end of R-1, R-2,
  R-3, R-4 and R-6; none was found for the end of R-5. Served model check: pass.
- **Open:** the adherence scores of R-2 to R-6 are stored (rc1/round-level/xc13) but no table of them exists, so no
  adherence value is given here.
- **Filled sentence:** "RC1 exploratory supplement (R-1 to R-6; exploratory, not registered, never pooled): all six
  blocks ended clean. 285 units over 6 blocks, 135 with an accepted plan; cost 88.97 USD. Deviations: DEV 32 to 36.
  Limitations: X1, X5, X6; low and high effort ran after medium, so effort cannot be told from time; binary hashed
  before every call through rv2.sh (sha256 a7d15e0c...)."

### 6.6 Record and execution fields (slots B and C)

- freeze facts for slot B (no output needed; L49): freeze 3190b5597; freeze record 3b30d4a9b; bin-root manifest
  cddd8b152; MG-769 re-recorded pass at 6834610c2 after a ledger-only reopen (DREG:341-378).
- reserve build (L47): manifest sha256 ___; its spend started after research's last evidence line, or after the mock
  or dry-run check (which, with time) ___; RC1 operator lines with a binary sha256 that does not match cddd8b152
  (expected 0) ___.
- E26 ran last among the 35 non-quiet entries (yes/no) ___ (DREG:306-307).
- research verdict that the last evidence line ended (date, time EST) ___ (L50; DEV:254).
- refused first attempts (entry, folder, code) ___ (L43; section 6.1).

### 6.7 Reproduction sheet (step W, Linux Track A, macOS A-ind)

Filled only after each step has run and research has reviewed it (TAC section 9). Never pooled with the record or
with each other.

- Per step (W; A-L1, A-L2, A-L3; M-L1, M-L2, M-L3): status (run / not run, with reason) ___; verdict counts by label
  (TAC section 8: reproduced, reproduced within tolerance, failed (cause), not reproduced (reason), not run in the
  record, out of scope, W finding) ___; report file and commit ___.
- Linux: distribution, kernel, compiler, standard library and Qt versions ___ (DEV:245). macOS: macOS, Xcode/clang
  and Qt versions ___ (DEV:248).
- Not reproduced (reason) per leg, including E26 in A-L3 and M-L3 (registered-only pipeline; TAC:459-463) ___;
  E41 or E49 host-timeout mismatches ___ (TAC:450-453) (L58).
- Paid outputs (recompute only; RP13:320-327): P-1 to P-12 labels per step ___.
- Template: "Step {W | Linux Track A | macOS A-ind} ({label as in deviation item 40 | 38 | 39}): {status}. {counts by
  label} over {n} entries; not reproduced: {list with reasons}. Same team; {not independent | independent host, not
  an independent group}."

## 7. Fill record (XC-14, 2026-12-12; the record-independent part)

Filled by research on 2026-12-12, after the owner's early end of the experiments (rulings §174). The offline entries had
all ended before it. Each sheet above now carries a "Filled (XC-14 ...)" block and a filled sentence. The paid lines
wait for the lead's closing records (7.6).

Sources, read-only: `C:/GIT/MidiGenesis-out/rc1/offline/` (per folder of record: `summary.json`, `E-NN/result.json`,
`E-NN/attempts.jsonl`), `operator.log` (sha256 4ef12ac097bb5aea...) and `operator-binary.log` (sha256
48fbdcf6dd35bbcb...). "RJ" below means the folder's `E-NN/result.json` (E39: `E39-r3/result.json`), cited by the
first 16 hex digits of its sha256 and the field name. Nothing under a holdout path was opened, listed, searched or
hashed; every listing excluded such names. No binary, build, token, provider or paid call was used.

### 7.1 What was checked here, and what was not

- Each RJ was hashed here (table 7.2). Every value in the sheets comes from RJ, `summary.json` or `operator.log`, with
  the field named.
- Not done here: the byte check of each folder against its manifest and the MidiGenesis-out custody copy (section 1.3
  checks 1 and 2; XC-10), and the FZ-06 per-call check (1.3 check 3; XC-09/XC-10). The bundle manifests hold a
  normalised copy (run paths and start times replaced, for example "run started <utc>"), so their per-file hashes
  cannot stand in for that check. Every "verified" value below therefore means "read from the hashed file"; each sheet
  stays open to XC-10's result.
- Holm: family values `{pfam}` were recomputed by hand from `scripts/experiments/multiplicity_registry.json` (sha256
  7b3c1117... as committed; 99c3e76da23144a4... is the same file with Windows line ends; m = 1 for every family except C13-R1, m = 2 with E43 and E59). Step 1.7 check a (against the
  R6-242 family table) and step 1.7(3) (the frozen-binary Holm call) wait for XC-12. The m = 17 values in 7.4 are the
  hand recompute of step 1.7 check b only.

### 7.2 Folders of record

| Entry | Folder of record | RJ sha256 | summary.json sha256 (16) | attempts lines | operator line (EST, rc, run outcome) | load column of the operator line |
|---|---|---|---|---|---|---|
| E01 | E01-r2 | f8bf2dcb0255038ea4add0960d4bce1ea0eefd1594c4ac19a31b41cd6e130ec9 | 056f2ec1a45d6ed6 | 2869 | 12-10 13:21:14-13:27:03, rc 0, selfcheck_failed (§173) | var-a start; agents 6 |
| E02 | E02-r2 | d4d0cc18dafe85f0c32309722b87bbdef2912727e1c9e130b848c1997b778021 | 201ceca443e76a91 | 2306 | 12-10 11:37:42-11:43:59, rc 0, complete | var-a start; agents 6 |
| E03 | E03-r2 | 4f333cf11a0262d07e2173df0026d66e694933916f05d2a495f81fcfc9317bdf | 5cf87f85c8bd7b93 | 10764 | 12-10 09:13:31-09:43:01, rc 0, complete | var-a start; agents 6 |
| E04 | E04-r2 | 18f0dcdb180cf17f988375860ab5e9210b7fc93ce35b1cc73ab0c8f0e6bf13f8 | 7cb9c3b778be1457 | 3756 | 12-11 09:22:10-09:31:55, rc 0, complete | var-a start; agents 6 |
| E05 | E05-r2 | 61441394992f6e9dd413e17c8ca39fa2c6d17b14767fb5c8d557c79adb3fbc92 | 1f78c63be0e766c0 | 1513 | 12-10 12:35:00-12:37:46, rc 0, complete | var-a start; agents 6 |
| E06 | E06-r2 | 75b535a55acf5d55451b271c2a1b94ed2bff73ad7b739442ddeecac0094b40b6 | 67fe3ae9df100315 | 15481 | 12-12 03:17:50-03:41:06, rc 0, complete | quiet window (qw-offline5.sh) |
| E07 | E07-r2 | aba1807f0df829a937a8cad18d1cb7055356fdafde74feba778938b0c3ec6b9e | fe81ce8b6ba25401 | 163 | 12-10 13:35:26-13:36:09, rc 0, selfcheck_failed (§173) | var-a start; agents 6 |
| E08 | E08-r2 | 951d8eaa38735ab80eb502143ccc90c6ad9078dfe2d10fc13bf6303a1476018f | db0f4e10dcdbec89 | 13117 | 12-10 08:51:35-09:13:31, rc 0, complete | var-a start; agents 6 |
| E09 | E09-r2 | ab4f9dbbccdc314ea3e62ac564e1165c7c3cf712d4d7ebbbe2720ee5c56eefcc | 7b28efe7efc0c5d6 | 512 | 12-10 13:32:43-13:35:26, rc 0, complete | var-a start; agents 6 |
| E10 | E10-r2 | 33671abc9de1500cc18bb29024da868858cd5eebb5e7bcd1241efa4483285588 | e10017ffa796531a | 306 | 12-10 12:41:09-12:42:10, rc 0, complete | var-a start; agents 6 |
| E11 | E11-r2 | 28c842d98b03c7a0e51627be98eff0ba38e102f6a21346b0ba20cedfd6f0989a | c0c0f41d16dfaf99 | 253 | 12-10 13:40:42-13:41:53, rc 0, selfcheck_failed (§173) | var-a start; agents 6 |
| E13 | E13-r2 | c9aa16df770caf3133c8accffd3931e03fd770e2a7987e8e218b385ba1578cff | a91e4c3f6b6a36ec | 13 | 12-10 13:21:12-13:21:14, rc 0, complete | var-a start; agents 6 |
| E14 | E14-r2 | b31bd475f895c990e700ed11580563d435a93b1838302c2e99f2dfb33a8d9acf | 026a7e04f307b0c1 | 14 | 12-10 13:29:13-13:29:15, rc 0, complete | var-a start; agents 6 |
| E15 | E15-r4 (none of record; not_run) | none (no result.json) | a452caf2dc144da9 | 3132 | 12-12 00:36:52-03:17:48, rc 3, selfcheck_failed | quiet window, overlapped by engineering 00:46-02:40 (§171) |
| E17 | E17-r2 | 54fdf5625dcc43c88587e4e20959030907d65f106dfbc4ba603d0379429e4f09 | ee05cf764a4c87d8 | 1590 | 12-10 11:30:22-11:37:14, rc 0, complete | var-a start; agents 6 |
| E26 | none (not_run, §98) | none | none | none | 12-11 09:21:56 "E26 RECORDED not_run" | none |
| E29 | E29-r2 | 011070981f8192ccd795f4f8c2921de7a4557c8a42ab60577937584eefd0a203 | 8247f9971c882f55 | 19341 | 12-12 03:41:07-04:13:21, rc 0, complete | quiet window (qw-offline5.sh) |
| E31 | E31-r2 | 1de460edaf724a84c0ca2c9047d64e4397c3fea953dba6908e8adfdd36c5885c | 862bba0cf7c05ba5 | 3323 | 12-10 09:43:02-09:52:57, rc 0, complete | var-a start; agents 6 |
| E32 | E32-r2 | 48cd079c3f76a7b103a0f52af06e490d3059be02dc3b953286b828702fad3308 | 46b75fbe3b19db32 | 2222 | 12-10 01:00:27-01:07:50, rc 0, run_failed | var-a start; agents 6 |
| E34 | E34-r2 | fbe9ecd8ff1a5674c1b3db8173e0b8761abf08641d46c868daf74da25268463d | bb00f24901111536 | 15 | 12-10 13:32:36-13:32:39, rc 0, selfcheck_failed (§173) | var-a start; agents 6 |
| E35 | E35-r2 | c100dc4e74c828a1455cde531ec1446713fde29f242bcbaee23c01e7c838c61f | 8a081425ec5cf67b | 79 | 12-10 13:41:54-13:41:57, rc 0, complete | var-a start; agents 6 |
| E36 | E36-r2 | a657f59e1c0ff07f94ee6cb06bdc10af0413cd643c36e2144cb45994a1618caf | 4c5e024d442305af | 21 | 12-10 13:32:25-13:32:32, rc 0, selfcheck_failed (§173) | var-a start; agents 6 |
| E39 | E39-r3 | 7a340354e20857c6170ec03023d662bec426eb674987a9fee54c009b875c30e7 | none (single-entry run) | 10 | 12-12 04:56:08-04:56:12, rc 0, outcome support | after the quiet window; staged records |
| E41 | E41-r2 | bc006166b2b1f7578fdd95fae4c6ab9283f5269fb71845c5adca4f063a5eeaa1 | 67bec15596135194 | 832 | 12-12 04:13:23-04:14:32, rc 0, selfcheck_failed (§173) | quiet window (qw-offline5.sh) |
| E42 | E42-r2 | 045361f122ddbdc5345b72e459a29ff9a2a64ea617766143407776fc25895494 | a30d0dfc7bb34143 | 303 | 12-10 11:37:15-11:37:42, rc 0, complete | var-a start; agents 6 |
| E43 | none (not_run, holdout_sealed) | none | none | none | no operator line | none |
| E44 | E44-r2 | 765a83c4e16321f9a85b3632a4ee1440f6ed7ad5d7b67bfc4f7f61176067d416 | 4367571528fed9b4 | 493 | 12-10 11:44:00-12:03:33, rc 0, run_failed | var-a start; agents 6 |
| E46 | E46-r2 | f565fd60c3244463d05348fa2156522c7c57e3619a9f755b0c0a85b1be06af2a | 1e6240a428f0ee16 | 14 | 12-12 04:14:34-04:54:53, rc 0, complete | quiet window (qw-offline5.sh) |
| E47 | E47-r2 | d0b212c547337dee7508e16badaa52ca3f2644c0638a6aab270a7ffce0ab5760 | d75bcadb5686918a | 72 | 12-10 13:31:28-13:32:24, rc 0, complete | var-a start; agents 6 |
| E48 | E48-r2 | cad3f5d3d5b46705a44195b3e0326711ee222813220afa9cdc29b471ebf9b6c7 | 2f64fda9158bf73e | 759 | 12-10 12:37:47-12:41:04, rc 0, selfcheck_failed (§173) | var-a start; agents 6 |
| E49 | E49-r2 | 2c84a74a8265192d6c88e380bffc500382c4bd4bda5e84a4feef76d2f42f268d | 26c31447f8a259a3 | 377 | 12-12 04:54:55-04:55:49, rc 0, selfcheck_failed (§173) | quiet window (qw-offline5.sh) |
| E50 | E50-r2 | 80fcf3c559eaf3dccb0ae54bfe8df8a1613db594829a792385e10c6bc8adedc5 | 6e8de42108ce65d6 | 7776 | 12-10 12:22:32-12:34:59, rc 0, complete | var-a start; agents 6 |
| E51 | E51-r2 | 11c76f3a2759d7dabea3a484ae655419283b51ed55f9bc5f294193d995d2b417 | 045fdf698f5014f3 | 5087 | 12-10 12:11:52-12:22:32, rc 3, complete (no bundle written) | var-a start; agents 6 |
| E52 | E52-r2 | 94e056d3e4c435277cc9387513cf16badeac9cb07af0d4ae95a0ce59c24bd320 | 143c9b5ea29befed | 19598 | 12-10 09:52:58-11:29:54, rc 0, run_failed | var-a start; agents 6 |
| E56 | E56-r2 | 33b6fbf4a13e2ca7ac94b0dad14e416c9e9ea84e1c07e9eb0315d18c72e468e6 | 398bb66fe1f3f161 | 11 | 12-10 13:32:40-13:32:42, rc 0, complete | var-a start; agents 6 |
| E57 | E57-r2 | 40bf048733f90bc6b5d944de97ecf5ee761321983772f8d716df747e8d94a4f6 | af0d80e796864b83 | 12 | 12-10 12:41:05-12:41:08, rc 0, complete | var-a start; agents 6 |
| E58 | E58-r2 | 10d66f7701aa68e2a3a77e75ac49f56eff5b96966fc45fbdc530f32f626ed8a4 | 162be9168abe18b6 | 11 | 12-10 13:32:32-13:32:35, rc 0, complete | var-a start; agents 6 |
| E59 | E59-r2 | 31b0218d15445c26a16f167ab56215780cca5cd0b032338932ebe14ad22ec57b | 2e340ced1e30643c | 493 | 12-10 13:30:04-13:31:28, rc 0, complete | var-a start; agents 6 |
| E60 | E60-r2 | b06b736adadfe913777f60baf8131ba5568f1d3075bc0118d17259f1d8689799 | e5c31d91da5dc6a2 | 580 | 12-10 13:29:16-13:30:04, rc 0, selfcheck_failed (§173) | var-a start; agents 6 |
| E63 | none (not_run, holdout_sealed) | none | none | none | no operator line | none |
| E64 | E64-r2 | 3d1f30a512d063523a2f5c6fdc6e9beab4a9306647d6e65ec4c2175473686fd9 | abc5f6cef897c9d2 | 710 | 12-10 13:27:03-13:29:13, rc 0, selfcheck_failed (§173) | var-a start; agents 6 |
| E65 | E65-r2 | f189a448b9bf3513f503f8d47b8b8da0c57352f0be47fd75a372201d7f868714 | 20526b7505884eb4 | 2751 | 12-10 13:36:09-13:40:42, rc 0, selfcheck_failed (§173) | var-a start; agents 6 |

"var-a start; agents 6" stands for the operator line's "concurrent paid line: room.log:21:29:37 var-a start" and its
agents-active count of 6, as logged; the same text stands on every line from 12-09 21:37 to 12-11 09:31.

### 7.3 Status counts (42 entries)

| Status | Count | Entries |
|---|---|---|
| complete, self-check pass | 23 | support: E02, E04, E05, E06, E08, E09, E39 (single-entry run, no summary.json), E42, E47, E50; null: E03, E10, E17; contrary: E59; not_estimable: E13, E14, E29, E31, E35, E46, E56, E57, E58 |
| complete, self-check "interval rule not applicable to check/census weights" (§173) | 11 | support: E01, E07, E11, E34, E36, E48, E60, E65; contrary: E41, E49, E64 |
| complete, rc 3, no bundle written | 1 | E51 (not_estimable) |
| not_run, attempted | 4 | E15 (end-of-run zip64 bundle failure, §172, item 65); E32 (analysis_error); E44 (analysis_error, analysis step at the 900 s bound, item 49); E52 (method_not_validated: fewer than 12 clusters) |
| not_run, never started | 3 | E26 (§98, item 54); E43 and E63 (holdout_sealed) |

By outcome: support 18, null 3, contrary 4, not_estimable 10, not_run 7 (total 42). Section 1.1a: planned 42;
attempted 39 (all but E26, E43, E63); skipped 3; result file written 38 (all attempted but E15; E32, E44 and E52 wrote
a not_run result); attempted and not run 4 (E15, E32, E44, E52); valid pending the XC-10 checks.

### 7.4 Holm values (hand recompute; step 1.7 a and step 1.7(3) wait for XC-12)

| Primary | raw p (RJ field) | family, m | `{pfam}` | `{p17}` (m = 17 count only, step 1.7 b by hand) |
|---|---|---|---|---|
| E02 | 6.103515625e-05 (primary.p_raw) | C02-R1, 1 | 6.103515625e-05 | 0.000793457 |
| E03 | 0.000573277473449707 (primary.p_raw, largest of 5) | C16-R1, 1 | 0.000573277 | 0.00630605 |
| E04 | 0.0 (primary.p_raw; "limit p used") | C15-R2, 1 | 0.0 | 0 |
| E05 | 4.3068839852573004e-14 | C05-R2, 1 | 4.30688e-14 | 6.46033e-13 |
| E06 | 1.873927703884808e-14 | C07-R3, 1 | 1.87393e-14 | 2.99828e-13 |
| E08 | 4.317124741065786e-05 | C09-R1, 1 | 4.31712e-05 | 0.000604397 |
| E10 | 0.125 | C13-R3, 1 | 0.125 | 1 |
| E17 | 1.0 | C17-R3, 1 | 1 | 1 |
| E29 | not_estimable, p = 1 | C06-R1, 1 | 1 | 1 |
| E31 | not_estimable, p = 1 | C18-R2, 1 | 1 | 1 |
| E32 | not_run, p = 1 | C18-R4, 1 | 1 | 1 |
| E43 | not_run, p = 1 | C13-R1, 2 | 1 | 1 |
| E47 | 0.00013905763626098633 | C04-R3, 1 | 0.000139058 | 0.00166869 |
| E50 | 0.04162065205950783 | C05-R3, 1 | 0.0416207 | 0.416207 |
| E52 | not_run, p = 1 | C01-R4, 1 | 1 | 1 |
| E59 | 1.0 (primary.p_raw, largest of 3) | C13-R1, 2 | 1 | 1 |
| E63 | not_run, p = 1 | C01-R3, 1 | 1 | 1 |

Threshold-adjacent values (X12): E50's raw p 0.0416 is the only family value between 0.01 and 0.10; its full-precision
value is the one shown. E04's 0.0 is the limit value written by the analysis (all 24 per-song recalls 1.0, no
variance), not a computed tail.

### 7.5 Fields of section 6.1, common to the entries that ran

- root_head: every "pre:" line in operator.log names run-root HEAD 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed (E39-r3:
  the staged root `C:/GIT/MidiGenesis-tmp/e39-root` at the same HEAD).
- record hashes logged before each entry: "record disk 053d6c96851470c1..." (CRLF) and "folded 43dd397e4e4069cd..."
  (LF), status_lines 0, ignored_lines 0, on every "pre:" line.
- per-invocation binary hash lines (operator-binary.log): 51 lines, all `binary_sha256=07c1b19096ea26f5...` equal to
  `expected=` with `manifest=cddd8b152` (all equal: yes). me2.sh's own sha256 is not written in either log: field open.
- refused first attempts (L43), from each folder's summary.json: E03 (067fc1974cf347f2), E04 (b30cab5ddb34de82), E08
  (78dfd00f00befe90), E15 (da09d68edbf6e6fb), E17 (47c599332dccd5f9), E31 (7a96b035b9da29b9), E32 (dc06129208848c51)
  and E52 (7f67eb792331cef3), each run_failed, not_run, wrong_build, nothing executed (operator.log 21:10:49
  correction); E15-r2 (6f2ca6934102bec8) dirty_tree. E15-r3 and E15-r4 then failed at the end-of-run bundle step
  (§172). E39-r2 was stopped by the lead before its E31 sub-run (operator.log 15:06:46; §95) and is not a record.
- quiet window (E06, E29, E41, E46, E49): intact. Before each, the driver logged 0 cl/ninja/ctest processes and a free
  gate.lock (operator.log 03:17:50, 03:41:07, 04:13:22, 04:14:34, 04:54:55), and the window ended at 04:55:49. Only
  E15-r4, which has no result, overlapped engineering load (§171).
- FZ-06 (1.3 check 3): not done here (7.1).
- concurrent paid line and agent count: column "load" of 7.2, as logged.

### 7.6 Paid evidence lines: filled 2026-12-12

RP-031 stage 1 and the paid supplement stage 2 (section 4) and the supplement R-1 to R-6 (section 6.5) are filled
from the closing records on main (c1101c723), experiments.md sections 6.3 and 6.5, rp031-report-v2.md and the stored
tables folder. The adherence table for R-1 to R-6 was added
on 2026-12-12 (rp-paid-items.md section 2; descriptive, no test).

### 7.7 Values that differ from an earlier text (reported, not corrected here)

1. E65: RJ secondary.deviation reads "56 non-default presets in this build (E65 states 23)"; primary.n_cells is 1,344
   (56 x 24), not the registered 23 x 24 = 552 (REV11 row E65).
2. E49: the primary's n is 40,010 cases over arms 1-3 (RJ primary.n_units), not the 80,000 (4 x 20,000) of the REV11
   row; §173 gives the same 40,010.
3. E17: the defined-only secondary keeps 12 songs (RJ defined_only.n_units; 12 dropped), against "10 songs" with a
   defined boundary in the development dry run (V2:24 (2)).
4. E39: 5 primaries reached the sign census (E02, E47 and E50 labelled; E10 and E17 not_estimable, sign zero), not
   the "8 of 17 representable" planned in REV11 row E39; RJ not_covered lists the binomial and AUC primaries as not
   representable.
5. E03: outcome null (RJ reason "dead zones remain: swing 60") although its raw p is 0.000573; the null follows the
   registered dead-zone condition, not the test.
6. E10 and E59: neither RJ holds the interpretation-guard check (no KEY or common-weight-set sensitivity field), so
   both rows carry no direction reading (section 1.6). E59's recorded outcome is contrary; that name goes to TR 7.2
   only.
7. Operator log 03:17:48 records E15 "timeout under the frozen runner, quiet machine"; §172 replaced that reason
   (item 65). The REV11 L43 row says E15 "ran as E15-r3"; it did not end with a result.
8. E51: operator line rc 3 with run outcome complete; the folder has no bundle-manifest.json or bundle.zip (the zip64
   class named in §172(3)).
9. E52: operator.log 11:32:37 names a disclosure item for E52-r2's not_run (rulings §38); no such item was in
   docs/lab/paper/deviations.md when the sheet was filled. Closed: it is item 67 (main c1101c723), now cited.
