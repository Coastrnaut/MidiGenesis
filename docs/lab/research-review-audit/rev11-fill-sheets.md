# REV-11 fill sheets (prepared before the results; every value field empty)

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
