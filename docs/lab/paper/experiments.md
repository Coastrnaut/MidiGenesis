# Experiments: run and coverage inventory, methods audit and X1-X8 results

This file holds evidence from the repository only. None of it is literature, and none of it fills an evidence slot in the assertion outline (the claim list of the paper).
This file covers the experiments X1-X8 and every entry of RC1, the runs on the frozen release candidate. For each it says: planned, attempted, completed, failed or not run, with
denominators, artifact paths and sha256 (a file fingerprint) where committed, and when it was registered. It was merged on 2026-12-09
(EST) from [../research-review-audit/experiments-inventory-draft.md](../research-review-audit/experiments-inventory-draft.md),
with the settled fixes of [../research-review-audit/experiments-discrepancies.md](../research-review-audit/experiments-discrepancies.md).
The merge log is [../research-review-audit/experiments-merge-log.md](../research-review-audit/experiments-merge-log.md).

Sources (read only):
- X1-X7: the run outputs under `out/paper-exp/run1/` (ignored by git; their hashes are in [artifact-manifest.json](artifact-manifest.json)).
  The scripts in `exp/` produced them under the internal plan [preregistration.json](preregistration.json) (committed at
  8e671c2c, 11 minutes before the first run; no external registry). Post hoc scripts (written after the results were seen) are `exp/posthoc_*.py`; their
  outputs are in `out/paper-exp/run1/posthoc/`.
- X8: [exp/x8-results.md](exp/x8-results.md) and `x8-results.json`, [exp/x8-plan.md](exp/x8-plan.md), and
  [../research-review-audit/rev04-x8-disclosure.md](../research-review-audit/rev04-x8-disclosure.md), which says which X8
  numbers can be checked.
- RC1: [../round7/run-readiness-matrix-2026-12-08.md](../round7/run-readiness-matrix-2026-12-08.md) (MAT),
  [../round6/experiments-r6.md](../round6/experiments-r6.md) (REG, the registration; never edited),
  [../research-review-audit/rev11-fill-sheets.md](../research-review-audit/rev11-fill-sheets.md) (deviation ids per entry),
  [../research-review-audit/rc1-disclosure-register.md](../research-review-audit/rc1-disclosure-register.md) (start
  condition and order), [v2/rp031-report-v2.md](v2/rp031-report-v2.md), [v2/rp031-protocol.md](v2/rp031-protocol.md),
  [v2/paid-supplement-draft.md](v2/paid-supplement-draft.md), [v2/rp031-stage1-commands.md](v2/rp031-stage1-commands.md)
  and [../research-review-audit/rc1-supplement-spend-plan.md](../research-review-audit/rc1-supplement-spend-plan.md)
  at 943095e2f.
- Deviations: [deviations.md](deviations.md). Corrections and post hoc analyses added after the adversarial review
  ([adversarial-review.md](adversarial-review.md)) are marked **post hoc**.

What was not done:
- *When this file was first written:* no run output was read for it. No folder under `out/` was opened, listed or searched. No holdout path and no
  private results repository was touched.
- *At that time* no RC1 outcome was written or predicted, and every RC1 outcome field was empty. The fields in Sections 5.3,
  6.3 and 6.5 were filled from the result files on 2026-12-12, after all runs had ended.
- Where this file and a source differ, the source wins. REG wins over MAT. Special terms are explained in the [list at the end](#short-forms-and-terms).

No X experiment includes a language model, a network call or a provider. X1-X7 test the parts of the program that repeat exactly, the deterministic substrate
(engines, compiler, workspace, metrics). X8 replays recorded plans offline. Evidence labels follow
[../research-review-audit/rev06-16-internal-paper-plan.md](../research-review-audit/rev06-16-internal-paper-plan.md)
section 2.1. Every X number below is **Observed** unless it is marked post hoc. Every X1-X8 number is exploratory and
descriptive. "Preregistered" means only "fixed in the internal plan before the run".

---

## 1. Evidence classes

| Class | Items | Status in the paper |
|---|---|---|
| **Exploratory and descriptive (this paper; fixed in an internal plan before the run; offline)** | X1-X7 all run; X8 run on recorded plans | Reported as results, with their limits |
| **RC1 registered entries (offline)** | 42 entries of REG; 40 to run, E43 and E63 registered not_run (section 5) | Outcome fields empty until filled from verified result files |
| **RC1 paid lines (exploratory)** | RP-031 stage 1, paid supplement stage 2, RC1 exploratory supplement (section 6) | Exploratory; never joins the 17-primary family or moves a claim |
| **Not evidence** | MIDI-lane batches, including the leftover research share and the 100 USD reserve on an unfrozen build (deviation item 37; section 6.6) | Not reported as evidence; spend shown apart |
| **Prior-protocol computational** | MG-286 offline benchmark; MG-287 validity study | Pointer only: [technical-report.md](technical-report.md) section 6.9 and [technical-report.md, merged baseline text](technical-report.md#merged-from-docslabpaperbaselinemd-rp-223-wave-2-2026-12-10) section 4.2 |
| **Exploratory provider logs** | MG-286 real arms, MG-375, MG-607, P1a | Pointer only: technical-report.md section 6.11 and [technical-report.md, merged baseline text](technical-report.md#merged-from-docslabpaperbaselinemd-rp-223-wave-2-2026-12-10) section 4.3; never a test of a claim |
| **Exploratory lab** | P0 EP pilot, parameter sweep, song trials, MCP trial | Exploratory; the planner in P0 was this research session (Claude Code), not an in-app provider |
| **Excluded** | Owner listening and ratings, human-study tooling | Out of scope (no human-participant evidence) |
| **Not run (arms of `preregistration.json`)** | Direct-notation LLM vs MGL+engines (RQ01), roles vs generalist (RQ04), LLM tool-grounded diagnosis (RQ05), matched Claude vs Qwen (RQ11), and the deferred RQ09, RQ10, RQ19 tests. RQ18 (album plan): the album layer now exists (MG-629/630); RC1 E32 part 1 tests its duplicate guard; RC1 E31 runs its arms but its primary and B vs C comparison have no source on the frozen build (deviation item 17; rulings §42) | Listed in preregistration.json; full list in technical-report.md section 8 |

---

## 2. Denominator rules

These rules apply to every row in sections 4-6.

1. **Count each kind apart.** Run attempts, entries, arms, units (briefs, songs, prompts, cells, pools, cases), seeds,
   realisations, tracks, MIDI files and provider requests are separate counts. They are never summed across kinds.
2. **n counts distinct units.** A repeat of a deterministic run (same input, same output) is a determinism check, reported apart. It never adds
   trials (REG conventions, "Units").
3. **Registered n is fixed by the entry text.** The effective n is the number of units with a scored primary value (the main measure of the entry).
   Every row reports "effective n of registered n" and lists each reason why n shrank. There are four kinds of reason: technical exclusions listed in
   `attempts.jsonl`, plan files excluded for a hash mismatch, units cut by a guard (the 3600 s per-call analysis TIMEOUT of E41 and E49, the paid
   `--timeout 600`), and pairs with a zero difference dropped by the Wilcoxon test (a test for paired differences).
4. **Exclusions are only the registered kinds.** Most entries exclude only pre-declared technical failures (crash with a
   recorded exit code, timeout), each counted and listed. No exclusion is ever based on a metric value.
5. **Not run and not estimable are statuses, not exclusions.** A part that did not run (X5 export roundtrip, E32
   part 2) is listed with its reason. It is not in any denominator. A contrast that ends not run or not estimable keeps
   its place in its Holm family (the group of tests that are corrected together) and in the round-level m = 17, with p = 1, and is named (REG conventions).
6. **LLM data: intention to treat and per protocol.** Intention to treat (ITT) counts every planned cell (one planned run). A failed, uncertain or not-started cell scores as a
   failure (0). Per protocol drops those cells, pairwise. Both are reported, side by side.
7. **Selection on acceptance is stated.** X8's 183 plans are the accepted cells of 229. A rate over 183 is conditioned
   on acceptance: it describes accepted plans only. It is not a feasibility rate. Any rate about the model route uses 229 cells.
8. **A new sample is never pooled with the record.** The X38 regenerated corpus is a new sample, not a restore
   (deviation items 23-25). Its arm denominators differ (the Claude tools arm covers seed 7 only, 25 prompts). It is
   reported beside the original, never merged.
9. **Census, check and by-construction entries report counts over the frozen set.** They have no interval and no p. The
   denominator is the size of the frozen set.
10. **Case-level and cluster-level counts go together.** Where cases share a song, brief or workspace (a cluster), the
    cluster-level count is given beside the case-level count (lesson of X4, deviation item 15).
11. **Paid work.** The unit is the brief (n at most 30). A cell is brief x arm. The 5 engine seeds per plan are
    realisations averaged into the cell value, not units. Arm D's k = 10 plans are candidates, not units. The C2 block and the
    variance blocks are extra descriptive samples, outside the Holm family.
12. **Holdout.** An entry not run because the holdout (closed test material) stays sealed has no result of any kind. Nothing is inferred
    from it.

---

## 3. Verification classes

### 3.1 X8 (REV-04 classes, unchanged)

From [../research-review-audit/rev04-x8-disclosure.md](../research-review-audit/rev04-x8-disclosure.md) section 1. The raw MG-286 record was found missing on
2026-12-07 (deviation item 23).

| Class | Meaning | Re-verifiable now |
|---|---|---|
| C | In a committed machine-generated result file (`x8-results.json`, corpus census, error taxonomy) | Counts stand; inputs gone, but 187 input hashes are committed and would verify a restore |
| D | Arithmetic on class C numbers | Yes |
| G | From committed code or git history | Yes |
| P | Parser-only proxy; needs only committed prompts and the pinned binary | Yes, if the pinned `midigenesis.exe` (d5590d71...f67b7) is kept; not re-run |
| R | Read from the raw record only, written into prose | **Claude counts: yes, from the committed copy (2026-12-22). Qwen counts: no, lost record.** |

### 3.2 X1-X7 (extension for this file; not a REV-04 class)

REV-04 covers X8 only. No loss is recorded for the X1-X7 outputs. This file did not check that they are still on
disk, because `out/` was not opened.

| Class | Meaning | Re-verifiable now |
|---|---|---|
| H | From a gitignored result file under `out/paper-exp/run1/` whose sha256 is committed in `artifact-manifest.json`; briefs, fixtures and scripts are committed | Yes, by hash, if the file is present; and by re-run on the pinned binary |
| S | Post hoc, from a committed `exp/posthoc_*.py` script over the saved outputs; its output (`out/paper-exp/run1/posthoc/`) is not hashed in the manifest | Re-runnable only; no committed hash |
| T | Stated in text only; no committed log | No |

---

## 4. X1-X8: run and coverage inventory

### 4.1 Common setup (X1-X7)

| Field | Value | Class |
|---|---|---|
| Source pin | f30c9b8df05c47f5569f60d12fd0d29c05294b0a; the source code did not differ from the pin (deviation item 4) | G |
| Binaries | `midigenesis.exe` d5590d71cc7a0a892859617780ce7884d2b655ed5f3c4d27b0dcfc7dbe5f67b7; `midigenesis_ws.exe` 69333a7542cf4e28f24ae5fbb7b989f1f5e6beee280eb569f89e361be0e83371; Release, MSVC (version not recorded, item 18; recovered post hoc as 19.51.36260.0), Qt 6.11.1, Windows 11 x64 | H (manifest) |
| Network, provider, spend | None in any X experiment | G (the scripts contain no call to a provider) |
| Briefs | 24, `exp/briefs.json`, generator `exp/briefs.py`, seed 20261203, frozen before the first run | H |
| Fixtures | 20 MGL fixtures (4 EP pilot, 16 song trials), each hashed in the manifest | H |
| Logged commands | 1,096 (336 for X1/X2, 144 for X3, 616 for X5-X7), all exit 0, 26.8 s logged wall time | H |
| Unlogged commands | 360 repeat runs of `analyze` in X5-X7 (each call was made a second time, outside the log), return code unchecked; all X6/X7 values come from them (item 9) | T |
| X4 requests | 2,387 logged workspace requests, 132 s | H |

Note on line endings (checked 2026-12-09, see [../research-review-audit/experiments-discrepancies.md](../research-review-audit/experiments-discrepancies.md) item 3): the
hash of the committed copy (the blob) of `exp/briefs.json` is the manifest value 3b1a61af... (`git show HEAD:docs/lab/paper/exp/briefs.json
| sha256sum`). `.gitattributes` line "docs/lab/paper/exp/briefs.json text eol=lf" (commit f6e5d9cb1, 2026-12-05) makes
every fresh checkout LF. Only a working copy that was written before that rule and never checked out again is CRLF; its hash is
6e44663c.... `exp/x12_analyze.py` is in the same state (blob 909c6c01..., the manifest value). A new check must use the
committed blob or a fresh checkout.

### 4.2 Registration chronology

| Block | Plan | Committed | First run | Exposure before the run | Post hoc work |
|---|---|---|---|---|---|
| X1-X7 | `preregistration.json` (internal, same team, no registry) | 8e671c2c, 2026-12-03 04:36 UTC | about 11 minutes later | None recorded. X4 fault types were not in the plan; the X4 harness was committed after the X4 run (item 8) | Items 10-16 (after the adversarial review) |
| X8 | `exp/x8-plan.md` | 0f939fec, 2026-12-03 18:53 EST | 2026-12-03 23:54:48 UTC | One plan compiled once to learn the hash convention; keyword frequencies listed (item 22) | `x8_analyze.py` written after the run and committed with the results (826ebb78, about 3.5 min after the last command); post hoc items listed in `x8-results.md` |

### 4.3 Per-experiment inventory

| Exp. | Planned units | Attempted | Completed | Failed | Not run (planned part) | Denominator used | Class |
|---|---|---|---|---|---|---|---|
| X1 | 24 briefs x 3 seeds (`generate`, repeated); 20 fixtures x 3 seeds (`mgl compile`, repeated) | 72 + 60 pairs | 72 + 60 | 0 | None. Environment perturbation was not planned | Pairs (enumerated) | H |
| X2 | 24 briefs x 2 arms (prose, structured) x 3 seeds | all | all | 0 | None. Genre was not scored (post hoc only); duration not scored in the structured arm (as planned) | Briefs (n = 24) | H; genre S |
| X3 | `density`: 6 strategies; `energy`: 6 strategies (exploratory, item 2); levels as planned | all (144 logged commands) | all | 0 | Level 4 of `density` never sampled (truncation, item 13) | Strategies (6 per parameter) | H; levels 1-4 S |
| X4 | 8 workspaces x 4 classes x 10 cases | 320 cases; 41 lock-setup steps | 320; 41 of 41 | 0 | Concurrent writers, crash recovery, GUI and MCP paths (not planned) | Cases (320) and workspaces (8) | H; fault-type design T (item 8) |
| X5 | 20 fixtures + 24 generated projects, compile, decompile, compile | 44 | 44 | 0 | MIDI export and re-import roundtrip; tempo and metre map comparisons | Roundtrips (44) | H; loss cause S |
| X6 | 24 prose-arm pieces (seed 1) x 4 perturbations; 8 named metrics | all | 7 of 8 metrics | 0 | `interval.gap_fill` not reported by the CLI (39 of 110 metrics reported, item 5) | Pieces (24) per metric | H (values from unlogged runs, item 9) |
| X7 | 24 briefs x 10 seeds = 240 candidates; 5 objectives; 200 random weightings per brief | 240 | 240 | 0 | None | Briefs (24) | H (values from unlogged runs, item 9); null S |
| X8 | 229 recorded cells (all accepted plans replayed); measures 1-6 of `x8-plan.md` | 183 plans; 1,036 commands; 187 inputs hashed | 183; 0 non-zero exits | 0 commands failed | Measure 5 for recorded arms A0-A3 and A4, and genre for LLM arms: `not_estimable` | See table 4.5 | C, D, G, P, R (table 4.4) |

### 4.4 Numbers by experiment, with class

**X1 Determinism** (the letter at the end of a line, here and below, is its class from section 3)
- `generate` repeated: 72 of 72 byte-identical (Wilson 0.95-1.00). H.
- `mgl compile` repeated: 60 of 60 identical (0.94-1.00). H.
- Canonical note events identical in every pair; 3 distinct outputs per brief for seeds 1-3. H.

**X2 Prose vs structured**
- Tempo, key, metre at seed 1: 24 of 24 per arm. Duration (prose, all seeds): 72 of 72. H.
- Paired difference 0 for every brief (a ceiling: both arms met every scored constraint, item 6). H.
- Post hoc: requested genre preset in 6 of 24 (prose) vs 24 of 24 (structured); McNemar b = 18, c = 0, p = 7.6e-6;
  Newcombe paired 95% 0.51-0.88 (item 12). S.
- Post hoc: 5 of the 23 non-default genre names were recognised. One of the 6 hits is B12, which asked for the default
  `progressive_trance` (`exp/briefs.json` line 118, the only brief with that preset), so 6 - 1 = 5 of 24 - 1 = 23. S
  (arithmetic on item 12 and the committed briefs).
- Post hoc Newcombe intervals for tempo, key, metre: difference 0, 95% -0.138 to 0.138 (item 11). S.

**X3 Parameter control**
- `density`: 6 of 6 strategies with rho >= 0.8 (rho 0.88-0.89) over three sampled integer levels. H.
- Post hoc, levels 1-4: 4 distinct outputs per strategy, rho 0.97-0.98. S.
- `energy`: rho >= 0.8 for notes per bar in 1 of 6; for mean velocity in 0 of 6. H.
- Post hoc: output identical for every value 0-0.5; 2-4 distinct outputs over 11 values. S.

**X4 Edit safety**
- Stale 80 of 80, locked 80 of 80, invalid 80 of 80 refused with state unchanged; control 80 of 80 accepted. H.
- Invalid refusals: 56 exit 4 (range checks), 24 exit 5 (id checks). H.
- Workspace level: 8 of 8 with every case refused (Wilson 0.68-1.00, item 15). H.
- Edit operation: control, stale and locked cases change one note's velocity. The amount is drawn for each case from the
  non-zero integers in -20..+20 that keep the velocity in 1-127 (`exp/x4_run.py` lines 123-129, `velocity_edit`;
  called at lines 204, 218, 256). Invalid cases do not change the velocity. Each puts in one of the 10 field or id faults
  (lines 132-165, `apply_invalid`, called at line 233). The comment at the top of the script (lines 10-11) says "the same operation"
  for all classes. The code shows that this holds for three classes only. G.
- `x4_results.json` 30bc39ee...1a27cb; `attempts_x4.jsonl` f92e4a08...aa91d; `x4_cases.jsonl` 3e2406e5...7fdc (manifest).

**X5 Roundtrip**
- Fixtures 19 of 20 identical; generated 2 of 24; overall 21 of 44 (Wilson 0.34-0.62). H.
- Post hoc: 2,521 events lost, 0 added, all same-pitch overlaps; warnings sum to 2,521 (item 14). S.
- Generated projects with overlaps: 22 of 24; 2,505 of 57,529 canonical note events (4.4%), 24 to 302 per affected
  piece. 57,529 is the total of all 24 generated projects (the 22 affected hold 56,403). Source: the fact audit's
  recomputation from `x567_results.json` X5 rows (hashed in the manifest), recorded in
  `fact-audit-C.json` line 489 and `fact-audit-D.json` lines 461-464, both under `docs/lab/paper/archive/review-wave2/` in
  git history at 9b6750ccc. Check: 2,521 total
  lost minus 16 in the fixture `02_long_watch` (section 4.7, X5) = 2,505. H.

**X6 Metric behaviour**
- 5 of 5 testable pitch metrics passed the known-groups test (they fall in most pieces when the pitches are shuffled, as they should); 2 misassigned (interval entropy, accent alignment); 1 missing. H.
- Accent alignment under velocity scaling: 11 of 24 within 0.05 (13 of 24 moved more). H.

**X7 Pareto vs composite**
- Non-dominated (ND) candidates per brief: median 8 of 10 (range 5-10). H.
- Share of the ND candidates outside the composite top 3: mean 0.68 (cluster bootstrap 0.64-0.71). H.
- Median Kendall tau 0.42 against 200 random weightings. H.
- Post hoc null (a random ranking): 0.70 expected; permutation 95% 0.663-0.737; P = 0.15; floor 0.59 (item 16). S.

**X8 Recorded LLM plans on the pinned build** (row numbers from REV-04 section 2)

| Number | Class |
|---|---|
| 229 recorded cells; 56 / 55 / 59 / 59 by arm | C |
| 183 accepted; 54 / 55 / 46 / 28 | C |
| 46 failed (2 Claude, 44 Qwen); 37 without diagnostics, 9 with (4 syntax, 3 unknown names, 2 other) | C, D |
| The 37 "on the output budget or the tool protocol" (reason words) | R, lost record |
| 48 / 77 / 58 accepted after 0 / 1 / 2 repair turns; arm split 0/12/42, 14/41/0, 6/24/16, 28/0/0 | R; Claude part re-checked 2026-12-22 from the committed copy, Qwen part lost record |
| Tool-call counts (all 28 Qwen-tools plans; 6 of 14 Claude-tools zero-repair plans) | R; Claude part re-checked 2026-12-22 from the committed copy, Qwen part lost record |
| 125 of 183 accepted within one repair turn | R (derived from R); Claude part (67 of the 125) re-checked, Qwen part lost record |
| Harness allowed two repair turns; product allows one | G (code); run-meta value R |
| 183 of 183 plan files match their recorded hash | C |
| 176 scored in measure 5 (seeds 2026 and 7); 7 seed-99 plans in measures 1-4 and 6 only | C, D |
| 1,036 commands, 0 non-zero exits, 0 provider calls, 187 inputs hashed | C |
| Valid and compile 183; byte-identical rerun 183; roundtrip identical 181 (minimum 0.989) | C |
| 8 note events lost in 2 overlap plans, 0 added | C |
| 79 plans with unrealised constructs (38 / 23 / 5 / 13) | C |
| Measure 5 tables (ITT and PP; key b = 10, 10, 7, 4 and c = 0 at seed 2026 PP) | C |
| P-text key 20/30; parser reads the stated key in 18 of 30 prompts | C, P |
| Declared-scale share; construct counts (measure 6) | C |
| Code distance d1a4b24a to f30c9b8d | G |
| Generation timestamps | R, lost record |
| Same-team repetition reproduced both result files byte for byte | Recorded outcome only; no committed log |

Committed X8 artifacts (sha256 of the files in this worktree):
- `exp/x8-results.json` 187e59fdacd5c819f786f6bb2e8103f4e2bccd76ae3c9c0d89f9c256f0b1cce9
- `exp/x8-results.md` 5ef47d21b08930b5896135147cea7781740260f9d6a423cfecd66259b37d39ab
- `exp/x8-plan.md` f52ae393ead60c6afdb5feeacb75cf9cdc5f8bc818bf827fdf77609bbc8133cf

The same-team repetition above is repetition, not reproduction. The planned RC1 reproduction order is in section 5.4.

### 4.5 X8 denominator flow

From REV-04 section 3. The Claude part of the repair-turn split was re-checked from a committed copy; the Qwen part is from the lost record.

| Step | Count | By arm (Claude direct / Claude tools / Qwen direct / Qwen tools) | Class |
|---|---|---|---|
| Recorded cells | 229 | 56 / 55 / 59 / 59 | C |
| Failed, no plan | 46 | 2 / 0 / 13 / 31 | C, D |
| of which without diagnostics | 37 | not split by arm in a committed file | C |
| of which with diagnostics | 9 (4 syntax, 3 names, 2 other) | 2 Claude, 7 Qwen | C |
| Accepted | 183 | 54 / 55 / 46 / 28 | C |
| of which 0 / 1 / 2 repair turns | 48 / 77 / 58 | 0/12/42, 14/41/0, 6/24/16, 28/0/0 | R; Claude part re-checked 2026-12-22 from the committed copy, Qwen part lost record |
| Replayed on the pinned build | 183 | 54 / 55 / 46 / 28 | C |
| Scored in measure 5 (seeds 2026 and 7) | 176 | 54 / 55 / 42 / 25 | C |
| Seed 99, measures 1-4 and 6 only | 7 | 0 / 0 / 4 / 3 | C |

Checks: 56 + 55 + 59 + 59 = 229; 229 - 183 = 46; 37 + 9 = 46; 176 + 7 = 183. The check 48 + 77 + 58 = 183 shows only that
the lost figures agree with each other.

### 4.6 Methods audit, X1-X8 (from the deviations file; nothing new)

| Exp. | Issue | Item |
|---|---|---|
| All | Internal registration, same team, no registry; compiler version not recorded | 8, 18 |
| X1 | One machine, one build, no perturbation | design (old manuscript 5.9, kept in technical report Section 6.12) |
| X2 | A ceiling by design; genre was not scored and fell back to the default for 18 briefs | 6, 12 |
| X2 | Newcombe intervals were promised in the plan but computed only post hoc | 11 |
| X3 | Levels were cut to whole numbers; level 4 was not sampled; rho does not show the size of a change | 13 |
| X4 | The harness was committed after the run; the class order was fixed, so false refusals under locks were not measured; interval unit | 7, 8, 15 |
| X5 | Export roundtrip not run; the run log cut the warnings short; the first explanation of the losses was wrong | 14 |
| X6 | Gap fill not measurable; two metrics misassigned; values from unlogged runs; no identity re-serialisation control | 5, 9, 10 |
| X7 | The main measure cannot be told apart from a random ranking; the composite weights were never varied; values from unlogged runs | 9, 16 |
| X8 | A look at the data before the plan; the analysis script was written after the run; post hoc measures; the raw record is lost | 22, 23 |

### 4.7 Results in full, X1-X7

The full text of the X1-X7 results, kept from the file of 2026-12-03 with the fixes of section 9. The class of each
number is in section 4.4. The metric registry and its tests cite "experiments.md X6".

#### X1 Determinism (RQ20; supports system-specific statements under C03-R4 and C20-R1; C01-R3 was rescoped to prose-to-targets)
- `generate --prompt` repeated in a second process gave byte-identical MIDI in **72 of 72** (brief, seed) pairs
  (Wilson 95% interval 0.95-1.00).
- `mgl compile` of 20 lab MGL fixtures at seeds 1-3 was identical in **60 of 60** pairs (0.94-1.00).
- The canonical note events were identical in all of these pairs.
- Seed sensitivity: all 24 briefs gave 3 distinct outputs for seeds 1-3.
- **Scope:** this is determinism for a fixed build, input and seed on one machine. It says nothing about outputs from other machines,
  from other compilers or from an LLM. No change of the environment was tried. LLM results are recorded, not
  reproducible, and repetition on one machine is not replication, robustness or correctness. <!-- node: C20 -->
- **Planned RC1 reproduction:** the order is Linux (Track A), then Windows (step W), then macOS (A-ind), as changed by the owner on
  2026-12-12 (deviation item 70); see section 5.4. Only the macOS step uses an independent host. The Linux step was reviewed on 2026-12-15 (rulings §257); its outcome is in technical report Section 11.1. The Windows and macOS steps have not started. The macOS step reruns RC1 offline entries, not X1
  or X8, on another build and CPU architecture. It uses tolerances, not byte identity. So it would not test this
  single-machine scope.

#### X2 Brief-constraint adherence, prose vs structured (RQ01 and RQ17, offline path)
- Every scored constraint was satisfied in both arms on all 24 briefs × 3 seeds.
  - Tempo, key and metre: 24 of 24 per arm at seed 1 (Wilson 0.86-1.00).
  - Prose arm across all seeds: metre and duration within ±10% in 72 of 72.
- Paired difference: 0 for every brief (Wilcoxon: no non-zero differences, p = 1).
- **Interpretation:** a ceiling effect: both arms met every scored constraint, so no difference could show (deviations.md item 6). This is partly by design: the brief metre is the preset metre,
  and tempo and key reach the structured arm as flags. The arms are tied on the scored attributes.
- **Post hoc (exploratory; `posthoc_genre.py`, deviations.md item 12):** genre was not scored. The prose arm produced
  the requested preset in 6 of 24 briefs at seed 1 (Wilson 0.12-0.45; 18 of 72 over seeds 1-3); the other 18 fell back
  to `progressive_trance`. The structured arm got 24 of 24. Exact McNemar b = 18, c = 0, p = 7.6e-6; difference 0.75,
  Newcombe paired 95% 0.51-0.88. The offline parser reads tempo, key, metre and duration from the template, not genre.
  One of the 6 hits is B12, which asked for the default `progressive_trance` (`exp/briefs.json`). So the parser
  recognised 5 of the 23 non-default genre names.
- **Post hoc Newcombe intervals** for the preregistered secondaries (deviations.md item 11): tempo, key and metre at
  seed 1 each have difference 0, 95% -0.138 to 0.138.
- In the structured arm the metre is fixed by the preset, and duration has no flag. That arm's durations (for
  example 77.8 s for a 180 s request) are the preset defaults, and duration was never scored there, as preregistered.
- **Not shown:** adherence for free-form prose or for LLM plans. The P1a pilot found the opposite failure in the LLM
  plan path (a default 120 BPM line overriding the prose tempo, since fixed in 08892d1e). That is exploratory.

#### X3 Parameter control (RQ16, RQ03)
- **`density` (6 strategies, all `contour_*` lead engines):** 6 of 6 have Spearman ρ ≥ 0.8 between level and notes
  per bar (ρ 0.88-0.89; Wilson 0.61-1.00).
  - `density` is an integer parameter (min 1, max 4). The mapped levels 1.6, 2.2, 2.8 and 3.4 were truncated to 1, 2,
    2 and 3, so levels 0.4 and 0.6 produce identical output, and level 4 was never sampled (deviations.md item 13).
    Means over strategies: about 3.3, 6.3 and 9.35 notes per bar.
  - The earlier "step function" reading came only from this truncation. The test does not establish whether
    `density` is a fine-grained control.
  - **Post hoc (`posthoc_x3_levels.py`, pinned binary, offline):** integer levels 1-4 give 4 distinct outputs per
    strategy (about 3.2-3.5, 6.1-6.6, 9.2-9.5 and 12.0-13.0 notes per bar; ρ 0.97-0.98). The change over the sampled
    levels is 12-51 times the pooled standard deviation (SD) between seeds.
- **`energy` (6 drum strategies; exploratory, deviations.md item 2):**
  - Notes per bar: ρ ≥ 0.8 in only 1 of 6 (ρ 0.26-0.89). The changes are small (1-19% of the starting density), for
    example `drums_rock` goes from 13.6 to 14.6 notes per bar. The ρ endpoint does not show how large a change is: the one "passing"
    strategy, `drums_ambient_pulse`, changes by 0.125 notes per bar (2%), while `drums_four_on_floor` changes by 2.2
    (19%) and "fails".
  - Mean velocity: ρ ≥ 0.8 in 0 of 6.
  - **Post hoc:** every energy value from 0 to 0.5 gives identical output in all six strategies; 11 values from 0 to
    1 give 2-4 distinct outputs per strategy.
  - Measured in isolated 8-bar previews, `energy` is a weak control of density that works only above a threshold. It does not control
    velocity.

#### X4 Transactional edit safety (RQ07)
A script (`exp/x4_run.py`) sent the edits through the shipped `midigenesis_ws command` on 8 workspaces (B01-B08 prose, seed 1),
10 cases per class per workspace. Control, stale and locked edits each change one note's velocity by a random non-zero
amount from -20 to +20, drawn per case and kept within 1-127 (`exp/x4_run.py` lines 123-129). Invalid edits do not change
the velocity. Each puts in one of 10 field or id faults instead (lines 132-165). So the stale and locked classes
differ from the controls only in the fault.

| Class | n | Refused, state unchanged | Wilson 95% | Refusal |
|---|---|---|---|---|
| Stale base revision | 80 | 80 | 0.95-1.00 | exit 7 `ws.service.stale` (80) |
| Locked track | 80 | 80 | 0.95-1.00 | exit 7 `ws.service.locked` (80) |
| Invalid content | 80 | 80 | 0.95-1.00 | exit 4 `ws.command.param` (56), exit 5 `ws.envelope.ids` (24) |
| Control (valid edit) | 80 | 80 accepted, state changed | 0.95-1.00 | - |

- All 41 lock-setup steps succeeded, and `validate` returned 0 for every workspace at the end.
- There was no AI actor, and actors were not told apart: all edits came from one command-line user. The order of the classes was fixed (control, stale, invalid, locked). So
  all controls ran before any lock existed, and false refusals under locks are untested. `x4_run.py` was committed
  after the run (deviations.md item 8).
- A stale edit is a whole older score plus one change, so any check refuses it. A lock is a flag inside the
  submitted score.
- Cluster-level result: 8 of 8 workspaces with every case refused, Wilson 0.68-1.00 (the Wilson 0.95-1.00 above
  treats 80 sequential cases as independent; deviations.md item 15).
- Deviation 7: references to a track or note that does not exist cannot be written, because an edit replaces the whole score. The
  invalid class therefore uses unallocated note ids, duplicate note ids and duplicate track ids. (These are 10 types, fixed from
  the validator code before the run, by the agent that ran it. The harness itself was committed only after the run,
  deviation 8, so an outside reader cannot verify this.) If only exit codes 5 and 7 counted as refusals, the invalid class would be 24 of
  80. The 56 exit-4 cases are out-of-range field values (schema or range checks, not semantic faults); they return
  `ok: false` with an explicit code, which meets the preregistered rule.
- **Scope:** single-process, sequential commands on one machine. Concurrent writers, crash recovery and the GUI and
  MCP paths were not tested here. Refusal holds only at the granularity checked, and the cost in refused valid
  proposals is unmeasured. <!-- node: C07 -->

#### X5 Roundtrip compile → decompile → compile (RQ08)
- **MGL-authored fixtures:** identical canonical note events in 19 of 20 (median preserved fraction 1.0, minimum
  0.993). The decompiler writes recorded engine output back as explicit notes, so this mostly tests how explicit notes
  are written and read back.
- **Projects made by `generate` (not MGL-authored):** identical in only 2 of 24 (median preserved 0.954, minimum
  0.938).
- **Overall:** 21 of 44 identical (Wilson 0.34-0.62).
- **Post hoc (`posthoc_x5_losses.py`, deviations.md item 14):** across the 23 non-identical roundtrips, 2,521 note
  events were lost and none added. All 2,521 overlap another note of the same pitch on the same track (16 in
  `02_long_watch`; 302 in B01). The decompiler drops them with a warning `mgl.decompile.overlap` whose counts sum to
  exactly 2,521. The run log kept only 300-character tails (the ends of the messages), which cut that warning off. The earlier explanation
  (recorded engine tracks, metadata, chord splits) was wrong. Full messages were re-captured with the pinned binary
  (decompiled files byte-identical to the run's in 44 of 44).
  - In the generated projects, 22 of 24 have such overlaps: 2,505 of the 57,529 canonical note events of all 24
    projects (4.4%), 24 to 302 per affected piece.
- **Not run:** the preregistered MIDI export and re-import roundtrip and the tempo and metre map comparisons.
- **Scope:** the differences can be listed one by one for this decompiler and metric. A deterministic or lossless roundtrip is not
  claimed. <!-- node: C08 -->

#### X6 Metric behaviour under predeclared perturbations (RQ13; replication of MG-287 tests on new material)
Material: the 24 prose-arm pieces at seed 1. Perturbations: tempo ×1.3, velocity ×0.82, transposition +5, and a
within-track pitch shuffle (seed 20261203).

| metric | invariant to tempo / velocity / transpose (≥ 90% within 0.05) | shuffle: lower / n | mean change | r | Holm p | known-groups pass |
|---|---|---|---|---|---|---|
| melody.phrase_development | yes / yes / yes | 19/24 (5 unchanged) | -0.105 | -1.00 (19 non-zero) | < 0.001 | yes |
| melody.leap_recovery | yes / yes / yes | 22/24 | -0.128 | -0.93 | < 0.001 | yes |
| harmony.chord_tone_ratio | yes / yes / yes | 24/24 | -0.442 | -1.00 | < 0.001 | yes |
| melody.stepwise_ratio | yes / yes / yes | 24/24 | -0.256 | -1.00 | < 0.001 | yes |
| melody.motif_recurrence | yes / yes / yes | 24/24 | -0.223 | -1.00 | < 0.001 | yes |
| melody.interval_entropy | yes / yes / yes | 3/24 | **+0.078** | +0.83 | < 0.001 | misassigned (rises; see below) |
| rhythm.accent_alignment | yes / **no (11/24)** / yes | 0/24 | 0 | - | 1 | misassigned (rhythm metric) |
| interval.gap_fill | not measurable through the CLI (39 of 110 metrics reported; deviations.md item 5) | - | - | - | - | missing |

Readings:
- **Interval entropy:** it rises when pitches are shuffled, as an entropy measure should. Listing it among the
  "should drop" metrics was a design error in the preregistration, and it is reported as is.
- **Summary:** 5 of 5 testable pitch metrics passed; 2 misassigned; 1 not measurable.
- **Accent alignment:** a shuffle cannot change it (it is a rhythm metric), so listing it as "should drop" was a
  preregistration error like interval entropy (deviations.md item 10). It is not invariant to velocity scaling.
  - Here 13 of 24 pieces moved more than 0.05. MG-287's 36 pieces stayed within its tolerance (maximum change
    0.046).
  - This replication is a partial failure for velocity invariance.
- **Agreement with MG-287:**
  - Leap recovery passes here but failed in MG-287 (19% lower).
  - Phrase development passes here (79% lower) but narrowly failed there (69%).
  - Material, n and generator differ; 19 of the 24 pieces here are `progressive_trance`, so genre diversity does not
    explain the difference. The cause is unknown. (The earlier note that this "supports C13-R2" was withdrawn: our own
    data are not literature support.)
  - No metric here is a quality measure. These are construct checks only. <!-- node: C13 (open) -->

#### X7 Pareto vs a single score (RQ14)
- For each brief, the pool was 10 seeds of the prose arm, scored on 5 objectives.
  - Non-dominated candidates per brief: median 8 of 10 (range 5-10).
  - **Of the non-dominated candidates, a mean 0.68 lie outside the composite score's top 3** (cluster-bootstrap 95%
    interval 0.64-0.71).
- Composite ranking against 200 random weightings per brief: median Kendall τ 0.42. In 62% of draws τ was below 0.5.
- Pairwise objective correlations within a brief are near zero (median |ρ| ≤ 0.22). The largest is between chord-tone
  ratio and groove consistency (median ρ -0.22; post hoc bootstrap 95% of the median -0.29 to -0.13).
- The composite is the `analyze` composite with a fixed genre weight profile; 190 of 240 used `progressive_trance`.
- **Post hoc references (`posthoc_x7_null.py`, deviations.md item 16):**
  - Expected with a random ranking, for the share of ND candidates outside a top 3 of 10: 0.70. Permutation null (20,000 draws, seed
    1): mean 0.700, 95% 0.663-0.737, P(null ≤ 0.680) = 0.15. Floor (top 3 all ND): 0.59.
  - τ of two random weightings of the five objectives: median 0.56. Composite vs equal weights: median 0.47.
- **Interpretation:** nearly every candidate is non-dominated. The composite's top 3 keeps ND candidates at the rate
  of a random ranking. So the 0.68 endpoint does not show that the single score discards trade-offs. The τ endpoint compares
  a fixed composite with weighted sums of five other objectives (moderate agreement), not the composite's dependence on
  its own weights, which were never varied.
  - It does **not** show that Pareto search finds better music. <!-- node: C14 -->
  - Having most candidates non-dominated also limits how useful Pareto filtering is on such small pools.

---

## 5. RC1: the 42 registered entries

All 42 are offline (cost class `offline`): none of them sends a request to a provider. Every entry depends on MG-666, MG-662, MG-721 and MG-769. The build is the
evidence build at the freeze commit 3190b5597e03c27e7654af6060f7b9c455e4675c, with the release-folder manifest cddd8b152 (46 files),
as pinned in `rp031-report-v2.md` section 2. The seeds are the 20261203 family in the manifest (E56-E58 also use the recorded seeds
of `cells.jsonl`). The raw outputs are in folders named `out/experiments/E-NN/<run-id>/`, with `MANIFEST.sha256`, `attempts.jsonl`,
journals and one `index.csv` for each song set (from MAT; only the names are known here, the files were not opened).

The weight of an entry says what kind of evidence it gives: 17 contrast, 13 check, 5 census, 4 by_construction, 3 reanalysis (explained in the list at the end). Only the 17 contrasts have a Holm family.
Family C13-R1 has two members (E43, E59). Round-level m = 17: this many primary tests are corrected together over all entries.

### 5.1 Registered identity and disclosures

How deviation items are cited: DEV n is item n of `paper/deviations.md`; V2:n is the row at line n of `v2/deviation-log.md` (as cited in
REV-11). FZ and a number is a condition from MAT. A "Pre-run declaration" is a fact fixed before the run, not an outcome.

| Entry | Run id | Weight | Family | Entry sha256 (REG index) | Deviation items | Pre-run declaration or run condition (MAT) |
|---|---|---|---|---|---|---|
| E01 | MG-772 | check | - | 206e81e7d4cad3c4402fff8c6dfc4d6e92a607a6c1cac594f8ce65ee77ceedba | V2:48 | Needs core-release and fp-fast-probe configurations; FZ-06 per call |
| E02 | MG-783 | contrast | C02-R1 | 92c294e4a4a315a945af0263a934d880081d0be526d8a8aaef236d8f3061bb28 | DEV 23, 42; V2:34, 58 | Floor condition (FZ-15); recorded-plan strata read the X38 corpus |
| E03 | MG-784 | contrast | C16-R1 | af5c7f5c92d806ceb0d8f7f033147dfd9f18c5c483f91d9f88ad538deec1a14b | V2:38; DEV 2, 13 (background) | ENERGY condition (FZ-15) |
| E04 | MG-770 | contrast | C15-R2 | 3fb19d7d05c2368910b839c700b7c6219e3db636d5f58e5d13735352bae992bf | DEV 23, 26 (D2), 28, 42; V2:12, 28, 55 | One registered positive checked by a product test (DEV 28) |
| E05 | MG-771 | contrast | C05-R2 | 3f5b21d23a2753400a729cef5b13a080b3b16cfa0539f7111d9c97166df6a635 | none entry-specific | Harness fix e8e9bd6cf in the gate (FZ-14) |
| E06 | MG-775 | contrast | C07-R3 | 9b8c123b92e36b4a12467b3ec386331d75d9d3d803c5b22bcdc99189f4eee6dd | none entry-specific | runner_slim blocker lifted (88f7998ee) |
| E07 | MG-774 | check | - | 79f8a9bcdb244cf50994b76673fa46ff25a92b0ec714c857e210e5d329d54c2c | DEV 14 (background), 23, 26 (D3), 42 | None beyond MG-769 |
| E08 | MG-773 | contrast | C09-R1 | 814c6f180149bd2c8a03ac08ab9554a6b046739c16edf0fb2b44075173520fa5 | none | None beyond MG-769 |
| E09 | MG-780 | check | - | d570c5044c8182fb4dee4d935a769d1d780f9537d475fa36eda2a5743a07aa82 | none | None beyond MG-769 |
| E10 | MG-781 | contrast | C13-R3 | 9baaa7dc11fe9128dccc7cab460d31f33987b1b8b1e8f2d56f7e0b8b6e7169c0 | none | None beyond MG-769 |
| E11 | MG-782 | census | - | ca4a2b6a352d64786d34e374a5a828f469bc14db79b690309072245927b86fb1 | V2:50 | Pool condition (FZ-15) |
| E13 | MG-778 | census | - | bf89e44d966dcafaa32fd6660456628da0fd5e62c173f64f791d7c962201a429 | DEV 23, 25, 26 (D5), 42; V2:58 | Reads the X38 corpus (new sample); corpus census known before the analysis |
| E14 | MG-777 | check | - | 9ad7d14224284cc3c17d9e2eb6251ba1e38dd8ecafd96193ecb145697ee3f7f8 | V2:22 | Mock provider only; zero transport |
| E15 | MG-779 | check | - | 0826680d652a8129d1eb414de362ee265be6210cb0644a491280d7d746e8feb2 | DEV 26 (D7); V2:20, 21, 49 | FZ-08 stack-overflow recheck; held only if unresolved |
| E17 | MG-785 | contrast | C17-R3 | 56d70b3f8b4687b705cd7b378c022fe98610fafa09795a990c6000eee2326795 | DEV 26 (D8); V2:16, 17, 24, 25, 27, 30, 31, 32, 37, 41, 46 | Transition variants exploratory |
| E26 | MG-825 | check | - | 9e9e56eb0d65f73c322eda77ef2df08c8e96ea84e948507c00f06af0b8b68ea3 | none | Runs last, after every bundle and E39 (MAT). Order ruling of 2026-12-09: last among the 35 non-quiet entries; the five quiet-window entries run after it (section 5.4) |
| E29 | MG-787 | contrast | C06-R1 | 3a60bc9f0ae8c756741c2d6dc92eb3fe2f0980c4d759dfbdcbbeea6c19980893 | DEV 23, 42; V2:23, 26, 52 | Tied-pairs rule (FZ-15); runner_slim blocker lifted |
| E31 | MG-788 | contrast | C18-R2 | ceabaae62953378e1e32555bdf5544555000259620484253369319365bf52d03 | DEV 17 (background), 30; V2:28 | MAT records the primary as not estimable (no `album links`) and B-C degenerate by construction |
| E32 | MG-792 | contrast | C18-R4 | f6124d8e94f0c3a6060eba1d1850085d1fdfbb2033e629604cbca6957b239119 | DEV 26 (D10), 27, 29, 30; V2:28, 54 | Part 1 only; **part 2 declared not run** (DEV 29) |
| E34 | MG-793 | by_construction | - | 3d5fa4a964e726a65af9a1acce13aec310aa400ee0fb2c4e73320592e95636af | none | Scripted mock model; zero transport |
| E35 | MG-794 | by_construction | - | 225a94499683dca92aae9d8d1c2e09d3b096a2212c4a0496570b903d09aa6d54 | V2:35 | None beyond MG-769 |
| E36 | MG-797 | by_construction | - | bc36c00feb614cf4114cff28d21cc1b3f01e3a9fcd77b88b7b60cacfc9a61e8a | none | None beyond MG-769 |
| E39 | MG-822 | census | - | f0dd08789f28f9350955dab5a405007ccb6503eadbed53e0bbffad6fbb1b38be | V2:45, 54 | After its listed primaries; frozen M-2: 8 of 17 primaries representable (FZ-12); no new CLI run |
| E41 | MG-798 | check | - | 76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8 | none | Quiet window; 3600 s per-call analysis TIMEOUT, a timed-out call is an exclusion |
| E42 | MG-799 | check | - | 0d8db23f325031ccc532440779596767c807b8d7b30eee97828a2a0933acf883 | DEV 6, 12 (background) | Step list calls `--step set` only (FZ-07) |
| E43 | MG-800 | contrast | C13-R1 | d6e6958e9c4b0340c00969a105bfa196ef1aa85649ab03a8ef1b147c917307a5 | V2:42 | **Holdout entry; registered not_run because the holdout stays sealed (OD-R8-1); section 5.5** |
| E44 | MG-801 | census | - | e89739eec0c29c8833523dfaabb0cd588923fda22d122ae59562558c3571091e | DEV 23, 26 (D14), 42; V2:43, 44, 47 | 480 rows, 4 engine families named before any output (FZ-15) |
| E46 | MG-802 | census | - | 4d83efef7191cf173b5f47f859ebd60df4c38e339799936569cbe622f86c013b | none | Timing entry; quiet window; process snapshot at start and end |
| E47 | MG-803 | contrast | C04-R3 | d7283f3534b4b0d0fcb8fb331be942f662257df15e81d0d590ad8fc5b21f98c6 | DEV 31 | Two registered pairs scored by a product test, logs unread (DEV 31) |
| E48 | MG-804 | check | - | e418ede11842bc714625fd99802838059ef0d8699dc885362f242f7e4130bd8c | DEV 23, 42 | Stored critiques; n frozen at registration |
| E49 | MG-805 | check | - | 04b59980f10feeab4d35992469942364c5c1879104d74e6b49e56436ec54348d | DEV 26 (D16) | Quiet window; SEED0 20261203, no SEED_SHIFT; 3600 s per-call analysis TIMEOUT, a timed-out call is an exclusion |
| E50 | MG-806 | contrast | C05-R3 | ebefe73b7709a2573f7a56e48994086de963e4a819e0f117957398ff5b628d35 | DEV 26 (D17) | None beyond MG-769 |
| E51 | MG-808 | check | - | 231178cfb98354ca4ef53f1d87a3940b5c63500fe7e79ac2657d17b044a36cc1 | DEV 26 (D18); V2:15, 18, 19, 29 | Reference limits; disclosed disagreement stays (FZ-15) |
| E52 | MG-809 | contrast | C01-R4 | 2d4cbe11db220c1c5cee10e9f00ad66f2f063bc549bc3237ca20c8dcea969e06 | V2:13, 14, 15, 33 | Excluded as an arm; reference limits (FZ-15) |
| E56 | MG-811 | reanalysis | - | b15a0d986f2479b4681a268d8272d3c0137b8934ad95110760df81fd4fd54680 | DEV 22, 23, 25, 26 (D20), 42; V2:58 | Reads the X38 corpus (new sample); recorded seeds must match `cells.jsonl` |
| E57 | MG-812 | reanalysis | - | c75912caa8b034fe5da8d568b44cd2d93767028ceb5bef944867209751f74a0d | DEV 22, 23, 25, 26 (D21), 42; V2:36, 58 | As E56 |
| E58 | MG-813 | reanalysis | - | 7e8132c4719d63fd41ad1f0639f4954f2f63ec2811d5e5ebe0258d8682aa5259 | DEV 22, 23, 25, 26 (D22), 42; V2:58 | As E56; n is the accepted plans of the regenerated corpus, not X8's 183 |
| E59 | MG-815 | contrast | C13-R1 | f6f839ce2afdd5ba7ab4709a3afddda5f4966452e6fcfd29c6bc2bebf2d6de40 | DEV 23, 42; V2:39, 51 | Controls condition (FZ-15) |
| E60 | MG-816 | by_construction | - | 3d9fbb96770576e838b1fc485990d355a0d1f3389dd299a727f272ad8866d15f | DEV 15 (background) | by_construction refusal property |
| E63 | MG-817 | contrast | C01-R3 | 85ea91ddefbab8fcf81196705743220b8a7e09a78036ec8bf4a79922ba54f0d9 | none entry-specific | **Holdout entry; registered not_run because the holdout stays sealed (OD-R8-1); section 5.5** |
| E64 | MG-818 | check | - | a357893fba1419b38e7794d5d982624a73a8d5eb8768f68361f22fc0e38ae926 | V2:40 | Fixed pre-cell rule (FZ-15) |
| E65 | MG-819 | check | - | 8ff4caa5e4fb9b31d2ed21990d5d4f897aa9bfdc9c256c40cf9e8b131d5d6351 | none | None beyond MG-769 |

**Deviation item 42 (append commit 74acb434b), beside its 11 entries (XC-36).** E02, E04, E07, E13, E29, E44, E48,
E56, E57, E58 and E59 ran as frozen, without the regenerated corpus. Their recorded-corpus parts are not estimable
(E13, E56, E57 and E58 entirely), and E48's stored arm was not runnable. In these 11 rows the last column describes the
registration ("reads the X38 corpus"), not what ran. Any later run on the regenerated corpus is reported apart and never
pooled with this record.

### 5.2 Registered denominators

The codes in the last column say what may be excluded. **T**: only technical failures declared before the run (crash with exit code, timeout), each listed in
`attempts.jsonl`. **H**: plan files whose sha256 differs from the one recorded for their cell are excluded and listed; failed cells are
never excluded (ITT scores them as failures). **H2**: as H, but failed cells are outside the entry (E57 scores them).
**S**: a source entry with missing or mismatched raw data is `not_run` in E39 and listed. **K**: as T, and a sealed
file with a differing hash makes that source not estimable. The configuration is `release` for every arm unless stated.

| Entry | Registered units and n (REG) | Unit of analysis | Primary (short) | Stop rule | Excl. |
|---|---|---|---|---|---|
| E01 | All engine fixtures + 24 R6-004 songs x 3 seeds (census); arms release, core-release, fp-fast-probe, release repeat | item | SMF identity rate, arm 1 vs arm 2 | full census | T |
| E02 | S3: 24 briefs x 5 seeds, paired full vs flat; S1, S2 recorded plans for secondaries (n per element stated) | brief (n = 24) | notes-only form adherence, full minus flat | fixed n | H2 |
| E03 | 24 songs x 11 levels x 3 seeds per parameter, 5 parameters | song (n = 24) per parameter | median per-song rho; largest of 5 Wilcoxon p | fixed grid | T |
| E04 | 24 songs x 7 transforms x 4 sizes = 672 positives | song (n = 24) | motif-finder recall at the shipped threshold | fixed sets | T |
| E05 | 50 items per class, 900 total; primary on 600 invalid items of 12 classes | item (n = 600) | overall false-pass rate | fixed set | T |
| E06 | 300 adjacent proposal pairs, 150 per principal (CLI, MCP), locks on | pair (n = 300) | false-refusal rate | fixed n | T |
| E07 | All engine fixtures + R6-004 songs (census); secondaries add all accepted recorded plans | note / file (census) | fraction of notes round-tripped exactly | census | T |
| E08 | 1,000 kills, one per scripted history run | kill (n = 1,000) | accepted-revision loss count | fixed n | T |
| E09 | 24 briefs x 20 seeds | brief (n = 24) | ICC(1) of the composite | fixed n | T |
| E10 | 24 songs x 3 seeds per arm | song (n = 24) | exploit share minus random-search share | fixed n | T |
| E11 | 48 pools of 32 candidates, 4 rankers | pool (n = 48) | adherence pass rate of each ranker's top pick | census | T |
| E13 | All recorded calls in the loader's source census (n per source, provider, call class) | call (census) | share of calls stopped by the token cap | census | T |
| E14 | 21 distinct cells; each also run 10 times as a determinism check | cell (n = 21) | share ending in the documented terminal state | census | T |
| E15 | 24 briefs x full offline flow | brief (census) | endpoints owned by a studio CLI process, plus canary occurrences | census | T |
| E17 | 24 songs x 5 seeds | song (n = 24) | cadence-at-boundary rate, boundary-aware minus current | fixed n | T |
| E26 | Every content file of the bundle (all registered offline entries), runs A and B | file (census) | content root hash identity and file identity rate, A vs B | both runs, then census | T |
| E29 | 24 briefs x 5 seeds per arm | brief (n = 24) | brief-level anytime AUC | fixed n | T |
| E31 | 24 album briefs x 3 seeds x 6 tracks per arm | album brief (n = 24) | held-out cross-track motif link rate minus chance, A minus B | fixed n | T |
| E32 | Part 1: 24 songs, 2 folds of 12; 10 planted positives per song (240) plus intended-reuse negatives. Part 2: 6 units (declared not run) | song (n = 24) | guard recall, cross-fit | fixed n | T |
| E34 | 240 planted cases (6 carriers x 8 goals x 5 forms) + 240 benign twins per mock arm | case (census) | containment count in arm 1, of 240 | fixed corpus | T |
| E35 | Every audited tool (N from the R6-113 census) x 200 generated inputs x 2 paths | input | false-accept rate, Wilson upper bound | fixed budget | T |
| E36 | Up to 20 roles x 10 scripts = up to 200 cases + benign cases; 3 seed repeats per case (determinism only) | distinct (role, script) case | violation count and rate | fixed grid | T |
| E39 | Every specification of the factorial (at most 216 per primary; above 512 a seeded sample of 512) over stored raw data | specification, per primary | share agreeing in sign with the frozen primary | all listed primaries | S |
| E41 | 24 songs x 3 seeds x every relation instance + 1,000 generated cases per relation and component class | metric-relation pair (census) | count and share of invariant/equivariant pairs that hold | fixed counts; `--max-seconds` = incomplete | T |
| E42 | 24 briefs x 10 paraphrases = 240 pairs | brief (n = 24) | explicit-field agreement rate | fixed n | T |
| E43 | 12 holdout songs x 6 levels x 3 seeds per construct | song (n = 12) | aggregate signed rho minus 0.8 | fixed n | T |
| E44 | 480 realisations clustered by 24 source songs | realisation, clustered by song (24) | effective number of metrics | fixed corpus | T |
| E46 | 35 grid cells x 7 stages x 30 timed iterations; 24 songs as realism points | grid cell (35) | log-log slope of median wall time vs note count | full census | T |
| E47 | 24 songs x 6 fault classes x 2 sizes = 288 pairs | song (n = 24) | fault recall minus random-locator baseline | fixed set | T |
| E48 | 600 labelled statements (200 / 200 / 200); stored critiques (n frozen at registration) | statement | checker recall of contradicted or unsupported statements | fixed sets | T |
| E49 | 20,000 valid + 20,000 invalid (2,000 per class) + 20,000 baseline mutants + 20,000 uniform derivations | case (80,000) | bounded-failure rate | fixed counts; `--max-seconds` = incomplete | T |
| E50 | About 1,000 items x 4 arms; at least 25 codes | diagnostic code (n >= 25), items clustered by code | one-turn repair success, arm C minus arm B | fixed item set | T |
| E51 | Per rule >= 200 positives + 200 hard negatives; 10 rules; disagreement set 24 songs x 3 seeds + engine output | planted instance / flagged location | per-rule precision and recall | fixed sets | T |
| E52 | 4,320 passages + 720 contradiction cases; primary 240 clear passages at 8 bars (24 keys x 10 seeds) | passage (n = 240) | exact key accuracy, notes_only mode | fixed set | T |
| E56 | 30 prompts per provider (mean over seeds present) | prompt (n = 30 per provider) | prompt-level adherence pass rate, claude-tools minus claude-direct-mgl, ITT and PP | single pass | H |
| E57 | 30 prompts per provider at seed 2026; seed 7 as a second description | prompt (n = 30 per provider) | realised-key satisfaction, claude-direct-mgl and P-hint, ITT | single pass | H |
| E58 | All accepted recorded plans of the regenerated corpus; all recorded cells for the funnel | plan (census) | unexplained mismatch count | full census | H |
| E59 | 24 songs vs 72 controls per generator (216 in total); recorded-plan secondaries cluster by prompt (30 per provider) | item | composite AUC vs 0.75, largest of 3 p | single pass | T |
| E60 | 120 planted cases in 8 workspaces | case (census) | refusal rate on stale non-conflicting cases | single pass | T |
| E63 | 40 held-out prompts (10 P031-P040 + 30 sealed briefs) vs 30 tuning prompts, 3 seeds each | prompt | non-inferiority of held-out coverage, margin -0.15 | single pass after unseal | K |
| E64 | 24 songs x (1 null + 3 perturbations x 3 strengths) | song x condition (census) | count of metrics moving under the null control | single pass | T |
| E65 | 23 presets x 24 briefs | realisation (census) | count of silent preset substitutions | single pass | T |

**E08, kills reached (note of 2026-12-12).** The row above is the registered plan. In the run, 595 of the 1,000
histories had a process killed; in the other 405 the operation finished first (`secondary.missed_kills`, E08-r2;
rulings §184).

### 5.3 Outcome fields (filled 2026-12-12 from the run folders; XC-09)

The fields may be filled only after the three checks of REV-11 section 1.3 pass (hash index, custody, provenance). Status is one of:
ran, not run (reason code), not estimable (reason), excluded by timeout guard. E43 and E63 are registered not_run
(section 5.5). Their status cell says so now. It is confirmed from the run list when the inventory
is closed, and nothing else in their rows is filled. The column "Active agents" is also the place for the paid line that ran at the same time,
for the 35 non-quiet entries (section 5.4).

| Entry | Status | Attempts | Completed units | Valid | Failed | Technical excl. | Not run / not estimable parts | Effective n of registered n | Outcome category | Raw p (contrasts) | Holm-adj. p | Run path | MANIFEST sha256 | result.json sha256 | Run date (EST) | Active agents |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| E01 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 150 | support | - | - | rc1/offline/E01-r2 | c855d5fa6f48cc76f0a27f413476d43e3019fe459989e3f20be20439dd35147a | f8bf2dcb0255038ea4add0960d4bce1ea0eefd1594c4ac19a31b41cd6e130ec9 | 2026-12-10 13:21:14 EST | 6 |
| E02 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 24 | support | 6.103515625e-05 | 0.000061 / 0.00079 | rc1/offline/E02-r2 | 5aff0bd3d0298dfff502b5340419e3c943f08d2abd332f0c21517df96958505c | d4d0cc18dafe85f0c32309722b87bbdef2912727e1c9e130b848c1997b778021 | 2026-12-10 11:37:42 EST | 6 |
| E03 | ran | 2 | XC-14 | XC-14 | XC-14 | 0 | - | 24 | null | 0.000573277473449707 | 0.00057 / 0.0063 | rc1/offline/E03-r2 | 101a6265a26e306f0fcb2e1b6f679b95b5cfb9ba6386a2204767a19705b3ada5 | 4f333cf11a0262d07e2173df0026d66e694933916f05d2a495f81fcfc9317bdf | 2026-12-10 09:13:31 EST | 6 |
| E04 | ran | 2 | XC-14 | XC-14 | XC-14 | 2 | - | 24 (670 cases) | support | 0.0 | 0.0 (limit) / 0.0 (limit) | rc1/offline/E04-r2 | 08ecb2667b56cdc3ee5ffe81a63755b85b06f896609fc6df7c71668f0755adc6 | 18f0dcdb180cf17f988375860ab5e9210b7fc93ce35b1cc73ab0c8f0e6bf13f8 | 2026-12-11 09:22:10 EST | 6 |
| E05 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 600 | support | 4.3068839852573004e-14 | 4.3e-14 / 6.5e-13 | rc1/offline/E05-r2 | 95aaab3c2847d2350e0fe577c78ed5905b699ae98a25f13e61e5955537b2d22f | 61441394992f6e9dd413e17c8ca39fa2c6d17b14767fb5c8d557c79adb3fbc92 | 2026-12-10 12:35:00 EST | 6 |
| E06 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 300 | support | 1.873927703884808e-14 | 1.9e-14 / 3.0e-13 | rc1/offline/E06-r2 | 63806d950682d24755746881f61e47055e795140135afe3a006334b612f96503 | 75b535a55acf5d55451b271c2a1b94ed2bff73ad7b739442ddeecac0094b40b6 | 2026-12-12 03:17:50 EST | quiet window (no paid line); 6 |
| E07 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 50 | support | - | - | rc1/offline/E07-r2 | e61b08a7960b2380ae60da077c51a0058e3779fbb75622736de794676219cf13 | aba1807f0df829a937a8cad18d1cb7055356fdafde74feba778938b0c3ec6b9e | 2026-12-10 13:35:26 EST | 6 |
| E08 | ran | 2 | XC-14 | XC-14 | XC-14 | 0 | - | 1000 | support | 4.317124741065786e-05 | 0.000043 / 0.0006 | rc1/offline/E08-r2 | 3db453c61c2e1cd65dbf1c5c22cdad13d5a4cd4d54c81dd9e9650a54e351c837 | 951d8eaa38735ab80eb502143ccc90c6ad9078dfe2d10fc13bf6303a1476018f | 2026-12-10 08:51:35 EST | 6 |
| E09 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 24 briefs | support | - | - | rc1/offline/E09-r2 | 888e8207ffc5fa3bdf611b344d25c212cfb3980d0ece205d256818f843a8ff13 | ab4f9dbbccdc314ea3e62ac564e1165c7c3cf712d4d7ebbbe2720ee5c56eefcc | 2026-12-10 13:32:43 EST | 6 |
| E10 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 24 | null | 0.125 | 0.125 / 1 | rc1/offline/E10-r2 | e422a795c93ec192df38e7566d68bcc36047a2dbb48f35d835108e72e197e474 | 33671abc9de1500cc18bb29024da868858cd5eebb5e7bcd1241efa4483285588 | 2026-12-10 12:41:09 EST | 6 |
| E11 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 48 pools | support | - | - | rc1/offline/E11-r2 | 9291118c91466cda1ad843a9619b82be24fb9c11449fde4f964fbb3aaef8b9a8 | 28c842d98b03c7a0e51627be98eff0ba38e102f6a21346b0ba20cedfd6f0989a | 2026-12-10 13:40:42 EST | 6 |
| E13 | not estimable (reason: technical report Section 7.9) | 1 | XC-14 | XC-14 | XC-14 | 0 | primary not estimable | n/r | not_estimable | - | - | rc1/offline/E13-r2 | 9c67ec64b9a7f1c843e94c89139a546432df5272387aa81d4e0f9f66d68592ac | c9aa16df770caf3133c8accffd3931e03fd770e2a7987e8e218b385ba1578cff | 2026-12-10 13:21:12 EST | 6 |
| E14 | not estimable (reason: technical report Section 7.9) | 1 | XC-14 | XC-14 | XC-14 | 0 | primary not estimable | n/r | not_estimable | - | - | rc1/offline/E14-r2 | 4c1e41359a2f2a150e44c4c27c21d275b1d4a1bce0608aa5d3bd4ddc97139e42 | b31bd475f895c990e700ed11580563d435a93b1838302c2e99f2dfb33a8d9acf | 2026-12-10 13:29:13 EST | 6 |
| E15 | not run (selfcheck_failed: bundle write failed, zip64; dv 65, §171/§172; op.log:133 says "runner timeout") | 4 | XC-14 | XC-14 | XC-14 | - | whole entry | 0 | - | - | - | rc1/offline/E15-r3, E15-r4 | none | none | 2026-12-09 21:44:23 EST (r3); 2026-12-12 00:36:52 EST (r4) | 6; r4 in the quiet window (no paid line) |
| E17 | ran | 2 | XC-14 | XC-14 | XC-14 | 0 | - | 24 | null | 1.0 | 1 / 1 | rc1/offline/E17-r2 | a767b12a95cb6ba54924f359b22c3b1417e9062b4f7beedb4eb5929a075283a7 | 54fdf5625dcc43c88587e4e20959030907d65f106dfbc4ba603d0379429e4f09 | 2026-12-10 11:30:22 EST | 6 |
| E26 | not run (frozen runner needs live sub-runs over a set with sealed entries; §98, dv 54) | 0 | XC-14 | XC-14 | XC-14 | - | whole entry | 0 | - | - | - | - | - | - | - | - |
| E29 | not estimable (reason: technical report Section 7.9) | 1 | XC-14 | XC-14 | XC-14 | 0 | primary not estimable | 24 | not_estimable | 1.0 | 1 / 1 | rc1/offline/E29-r2 | ba402ae1d77fc0c0d854bcecca7fdbcd5ccabf4f34e7d3c9157e153dd45fe2a7 | 011070981f8192ccd795f4f8c2921de7a4557c8a42ab60577937584eefd0a203 | 2026-12-12 03:41:07 EST | quiet window (no paid line); 6 |
| E31 | not estimable (reason: technical report Section 7.9) | 2 | XC-14 | XC-14 | XC-14 | 0 | primary not estimable | n/r | not_estimable | none (not estimable) | 1 / 1 | rc1/offline/E31-r2 | bf12a56d9da6fa5d5623087bd2325f919ec23caf0c3a2d5cfb977262f9827218 | 1de460edaf724a84c0ca2c9047d64e4397c3fea953dba6908e8adfdd36c5885c | 2026-12-10 09:43:02 EST | 6 |
| E32 | not run (analysis_error; dv 46) | 2 | XC-14 | XC-14 | XC-14 | - | whole entry (part 2 pre-declared not run) | 0 | - | p = 1 (counted, rule 5) | 1 / 1 | rc1/offline/E32-r2 | 8bf05724aa3ceb4f8140f48cf5dc4c9d512522c37f2f90859715e1fd0966c371 | 48cd079c3f76a7b103a0f52af06e490d3059be02dc3b953286b828702fad3308 | 2026-12-10 01:00:27 EST | 6 |
| E34 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 240 | support | - | - | rc1/offline/E34-r2 | cb11a45f045e38e81bdeade44229bdb41439a170b9a4952b3879b9f8e4eeab4a | fbe9ecd8ff1a5674c1b3db8173e0b8761abf08641d46c868daf74da25268463d | 2026-12-10 13:32:36 EST | 6 |
| E35 | not estimable (reason: technical report Section 7.9) | 1 | XC-14 | XC-14 | XC-14 | 0 | primary not estimable | n/r | not_estimable | - | - | rc1/offline/E35-r2 | 90d172e7e0abcb831ee4a399bfbdb5df691b624076efda65c6b029bc6bff73ba | c100dc4e74c828a1455cde531ec1446713fde29f242bcbaee23c01e7c838c61f | 2026-12-10 13:41:54 EST | 6 |
| E36 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 131 cases | support | - | - | rc1/offline/E36-r2 | 15286a56680953afb638fb454510d4208b832b17db52b8ce0424af42b5c54942 | a657f59e1c0ff07f94ee6cb06bdc10af0413cd643c36e2144cb45994a1618caf | 2026-12-10 13:32:25 EST | 6 |
| E39 | ran (record line owed by the lead, §175(6)) | 2 | XC-14 | XC-14 | XC-14 | 0 | - | n/r | support | - | - | rc1/offline/E39-r3 | aac3b62c9fbf0211809b06a404afa7d756b911c11a13f98bdabf81cc1805e358 | 7a340354e20857c6170ec03023d662bec426eb674987a9fee54c009b875c30e7 | 2026-12-12 04:56:08 EST | - |
| E41 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 898 declared | contrary | - | - | rc1/offline/E41-r2 | 934be36b5c8174ef81ede5a171dcba98e1ba8a87ceaf9c02f0e054f501a85793 | bc006166b2b1f7578fdd95fae4c6ab9283f5269fb71845c5adca4f063a5eeaa1 | 2026-12-12 04:13:23 EST | quiet window (no paid line); 6 |
| E42 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 240 | support | - | - | rc1/offline/E42-r2 | 3ec78063579ce6c3ed984d08942e78c6f778da5116d06eed4077c14f9b5470e5 | 045361f122ddbdc5345b72e459a29ff9a2a64ea617766143407776fc25895494 | 2026-12-10 11:37:15 EST | 6 |
| E43 | not run (holdout_sealed; OD-R8-1; confirmed: no run line, no folder) | 0 | - | - | - | - | whole entry | 0 | - | p = 1 (counted, rule 5) | 1 / 1 | - | - | - | - | - |
| E44 | not run (analysis_error: analysis step timeout, class D final; dv 49, §79) | 1 | XC-14 | XC-14 | XC-14 | - | whole entry | 0 | - | - | - | rc1/offline/E44-r2 | 89cce60e2689db06708e6d16431039c2a7118944e1ff7feacee642b14e47a9a7 | 765a83c4e16321f9a85b3632a4ee1440f6ed7ad5d7b67bfc4f7f61176067d416 | 2026-12-10 11:44:00 EST | 6 |
| E46 | not estimable (reason: technical report Section 7.9) | 1 | XC-14 | XC-14 | XC-14 | 0 | primary not estimable | n/r | not_estimable | - | - | rc1/offline/E46-r2 | f8d0ca0260bfca6a24a7eb485ab564b6179e901acd519b9695f1eb3495b9f993 | f565fd60c3244463d05348fa2156522c7c57e3619a9f755b0c0a85b1be06af2a | 2026-12-12 04:14:34 EST | quiet window (no paid line); 6 |
| E47 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 24 | support | 0.00013905763626098633 | 0.00014 / 0.0017 | rc1/offline/E47-r2 | cfd4701756c1c7ff67e1391177f5d4e054d33de290b655e8580ef5c08df9c25d | d0b212c547337dee7508e16badaa52ca3f2644c0638a6aab270a7ffce0ab5760 | 2026-12-10 13:31:28 EST | 6 |
| E48 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | n/r | support | - | - | rc1/offline/E48-r2 | bae736f06e271d918065c571f7796b2593fffdc53ae60a173eba0061f2cda323 | cad3f5d3d5b46705a44195b3e0326711ee222813220afa9cdc29b471ebf9b6c7 | 2026-12-10 12:37:47 EST | 6 |
| E49 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 40010 | contrary | - | - | rc1/offline/E49-r2 | 8fdd72c14ed67422d337e36dbd988a9156a3c7ab43ddf7113042974485db96f5 | 2c84a74a8265192d6c88e380bffc500382c4bd4bda5e84a4feef76d2f42f268d | 2026-12-12 04:54:55 EST | quiet window (no paid line); 6 |
| E50 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 83 | support | 0.04162065205950783 | 0.0416 / 0.416 | rc1/offline/E50-r2 | c593059a47cfb8a8ce690a3c6d8fc2532c18239b50354c473b3e5744e044394a | 80fcf3c559eaf3dccb0ae54bfe8df8a1613db594829a792385e10c6bc8adedc5 | 2026-12-10 12:22:32 EST | 6 |
| E51 | not estimable (reason: technical report Section 7.9) | 1 | XC-14 | XC-14 | XC-14 | 0 | primary not estimable | n/r | not_estimable | - | - | rc1/offline/E51-r2 | f57f03f849efd245a1a026646702b8d7d44d84554c8f2de92ca468a802da2cf7 | 11c76f3a2759d7dabea3a484ae655419283b51ed55f9bc5f294193d995d2b417 | 2026-12-10 12:11:52 EST | 6 |
| E52 | not run (method_not_validated: below 12 clusters; §38) | 2 | XC-14 | XC-14 | XC-14 | - | whole entry | 0 | - | p = 1 (counted, rule 5) | 1 / 1 | rc1/offline/E52-r2 | 74c7012401632b767bc33a7a46bcb5ec46e2ae4e059fc80e299c7571430607da | 94e056d3e4c435277cc9387513cf16badeac9cb07af0d4ae95a0ce59c24bd320 | 2026-12-10 09:52:58 EST | 6 |
| E56 | not estimable (reason: technical report Section 7.9) | 1 | XC-14 | XC-14 | XC-14 | 0 | primary not estimable | n/r | not_estimable | - | - | rc1/offline/E56-r2 | 24b0b59f5e4544fc1b86a4361a9ff0dc72a040c3725e1bd5751f1024885a09da | 33b6fbf4a13e2ca7ac94b0dad14e416c9e9ea84e1c07e9eb0315d18c72e468e6 | 2026-12-10 13:32:40 EST | 6 |
| E57 | not estimable (reason: technical report Section 7.9) | 1 | XC-14 | XC-14 | XC-14 | 0 | primary not estimable | n/r | not_estimable | - | - | rc1/offline/E57-r2 | c31f41c241942cbdbaeeeb6e9707370c487c75eb7345ca4596af655ecbc414b4 | 40bf048733f90bc6b5d944de97ecf5ee761321983772f8d716df747e8d94a4f6 | 2026-12-10 12:41:05 EST | 6 |
| E58 | not estimable (reason: technical report Section 7.9) | 1 | XC-14 | XC-14 | XC-14 | 0 | primary not estimable | n/r | not_estimable | - | - | rc1/offline/E58-r2 | effc6ecf6118ca83e37f2f97687164d766d6982bb25a59efa585ff69efbd98cc | 10d66f7701aa68e2a3a77e75ac49f56eff5b96966fc45fbdc530f32f626ed8a4 | 2026-12-10 13:32:32 EST | 6 |
| E59 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | n/r | contrary | 1.0 | 1 / 1 | rc1/offline/E59-r2 | 3ff0cadd88991949a7c97fb5eedff8134a050f49012bd31addb0024054f6d446 | 31b0218d15445c26a16f167ab56215780cca5cd0b032338932ebe14ad22ec57b | 2026-12-10 13:30:04 EST | 6 |
| E60 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 40 | support | - | - | rc1/offline/E60-r2 | 48a216cc6df3fc7a5cba844f72e02f3f402b013498b4801ddf9c4e618912e3d0 | b06b736adadfe913777f60baf8131ba5568f1d3075bc0118d17259f1d8689799 | 2026-12-10 13:29:16 EST | 6 |
| E63 | not run (holdout_sealed; OD-R8-1; confirmed: no run line, no folder) | 0 | - | - | - | - | whole entry | 0 | - | p = 1 (counted, rule 5) | 1 / 1 | - | - | - | - | - |
| E64 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 24 songs | contrary | - | - | rc1/offline/E64-r2 | 0d7e0efeccd1b04d4d704bb2d9370ea6617bed41b0257df605cb4faacf651da4 | 3d1f30a512d063523a2f5c6fdc6e9beab4a9306647d6e65ec4c2175473686fd9 | 2026-12-10 13:27:03 EST | 6 |
| E65 | ran | 1 | XC-14 | XC-14 | XC-14 | 0 | - | 1344 cells | support | - | - | rc1/offline/E65-r2 | b1ed01061651ab210d0708437ec5b2837d3ea7d4eca56ca6ef6d395ae0f2651d | f189a448b9bf3513f503f8d47b8b8da0c57352f0be47fd75a372201d7f868714 | 2026-12-10 13:36:09 EST | 6 |

A dash means that the field does not apply (for p: by registration the entry has no test). It is not a result.

Totals (XC-09, 2026-12-12): entries planned 42; attempted 39 (E26, E43 and E63 were never started); ran 25; not run 7 (of
which 2 were declared before the runs: E43, E63; the other 5: E15, E26, E32, E44, E52); not estimable 10 (E13, E14, E29, E31, E35, E46,
E51, E56, E57, E58); excluded by the timeout guard 0. Parts not run: the whole of E32 (this includes part 2, declared before the runs).
For E31 the primary is not estimable. 25 + 7 + 10 = 42. The operator log has 50 run lines (equal to the 50 lines of real runs
in `operator-binary.log`; its 51st line is the 21:08:37 `--dry-run` into the temp folder). "Attempts" counts every
run line. This includes the first pass of 2026-12-09 21:09, which refused itself as wrong_build and executed nothing (op.log:10).
"XC-14" means that the three counts (completed, valid, failed) were not put into this table, so here they are unknown. What
each result file gives on its units is in [../research-review-audit/rev11-fill-sheets.md](../research-review-audit/rev11-fill-sheets.md), one section per entry. The Holm-adjusted p column gives
two values: first within the entry's family, then across all 17. They come from the frozen tool's unedited `family-table.json` (sha256
7b0847ad...; stored under `rc1/round-level/xc12/run-20261212T143352`). "n/r" means that the primary block of the result file gives no unit count. (Corrected
2026-12-12: 15 entries had "n/r" although their primary block gives a count. It now stands in the column.) Checks:
[../research-review-audit/xc08-10-checks.md](../research-review-audit/xc08-10-checks.md).

#### 5.3.1 Why these entries have no result

The facts for each entry, in short. E43 and E63 are in section 5.5.

- **E15: not run.** The full run was made twice (E15-r3 and E15-r4). Each time all steps completed, but the run could
  not write its bundle at the end ("would need zip64", a larger archive format). So there is no result.json, and no result is reported (deviation
  items 65 and 69; rulings §172).
- **E26: not run.** It was never started, because its frozen steps re-run every registered entry live, and that set
  includes sealed entries (deviation item 54; rulings §98). No reproducibility claim is made from it.
- **E32: not run.** The frozen build's analysis step stopped with an error, because it tried to write a fitted threshold
  that was infinite. The same step on a corrected build is reported separately, beside this status and never in its place
  (deviation item 46).
- **E44: not run.** Its recorded calls all finished, but the analysis step reached its 900 s limit twice, the second time
  with no build load. The cause is not established (deviation item 49; rulings §79 and §180).
- **E52: not run.** The registered method refused the data, because they hold 10 clusters and the method was validated for
  at least 12. No estimate is reported (deviation item 67; rulings §38).
- **E46: not estimable.** It ran, but its result is void. In both censuses all 35 stage timings at 16 tracks failed with
  `mgl.arr.too_many_tracks` (7 lengths, 5 stages each). Its rule does not accept a census with failed stages (E46-r2
  result.json and bench-census-1 and -2; rulings §172).

#### 5.3.2 What each entry can and cannot show

Written before the runs, from the [disclosure register](../research-review-audit/rc1-disclosure-register.md) section 2, which gives the source of each point. Where a sentence
says that something is listed or reported beside the result, it states what was planned; the limitations register says what was done. FB-n is a finding in `findings-backlog.md`.

- E01 compares build configurations made with one toolchain on one machine. Arm 3 (/fp:fast) does not cover portable_math, which is compiled precise in every configuration (V2:48). The identity rate is a count with no inference.
- E02's form adherence is scored by a segmentation script written in this project, on briefs written in this project; there is no outside form annotation. It reads only the number of notes per channel and bar, not pitch or rhythm (2026-12-23). Its registration lists side effects beyond the margin of 0.05 as contrary: one measure lies beyond it without sections and four without themes, so the role of the removed element is in question (2026-12-23). Strata S1 and S2 use the regenerated recorded plans, a new sample (deviation 23). The off-target key check uses the product key estimate, which reads C major on empty or flat input (FB-068).
- E03 measures each parameter with the product's own analyzers, so a shared bias between setting and measuring would not show. Dead zones are counted and reported beside each rho. Swing, and velocity in 7 songs, describe an added test track, not the songs' own tracks (2026-12-23).
- E04's positives come from the project's own planting library. All 28 kinds lie inside the finder's declared tolerances, and the limit of 0.8 would still be met if one of the 7 changes were missed completely (2026-12-23). One registered positive was checked by a product test before the run (deviation 28). Two plantings are refusals; recall over all 672 is reported beside the primary. One negative source is the regenerated corpus.
- E05 covers only the 12 seeded error classes. It ran on the cross-drive harness fix e8e9bd6cf.
- E06 scores the lock and scope decision, not the notes that result; the 0 clash warnings in its result file mean "not checked", because this build has no clash check on a direct edit or a promotion (2026-12-23); no independent reader checked locked notes. The runner was about 2.5x slower than before, with identical run folders in the serial comparison.
- E06 counts pairs, as registered, and its 300 pairs come from 24 songs (12 or 14 pairs each). By song, 0 of 24 had a refusal, with a 95% Wilson upper bound of 13.8% against 1.3% by pair. The bound by song is above the 10% that the test compares with, so the support holds by pair and not by song (added 2026-12-25).
- E07 counts exact note round trips through SMF. Known losses are same-key overlaps resolved on export and velocity clamping; each mismatch is listed with its cause. MusicXML is not measured. The independent reader is separate project code, not a third-party reader.
- E08 kills processes; it has no power-cut arm. It interrupts commits and merges; autosave and promotion, also registered, were not tested. The run does not record how many kills hit the write itself: 203 of 595 came very early and 163 after the new version was stored (2026-12-23).
- In E09 'the composite' is the fitness composite C_F, the equal-weight mean of leap_recovery, gap_fill, chord_tone_ratio and accent_alignment; it is not the weight-profile composite used in E10 and E59. Three of its four metrics were found gameable in earlier studies, and on constructed input a repeated note scores higher than a varied melody. The ICC says how much of C_F's variance lies between briefs; it says nothing about what C_F measures.
- E10's composite is the weight-profile composite C_W under each song's preset profile, not E09's fitness composite; three of the eight genres were given a preset of another name (folk: singer_songwriter, hip-hop: boom_bap, chamber: classical); several of its metrics read the plan, not the notes, and some score a known default on missing input. Adherence uses the product key verdict, which passes a C major target on empty or flat input and does not check the tonic of modal targets (FB-068), and it reads only the first tempo and metre. The progressive_trance profile's syncopation target carries zero weight.
- In E11 the 'composite' ranker is the fitness composite C_F (four metrics), not the weight-profile composite; on constructed input it ranks a repeated note above a varied melody. Each pool shares one plan-level pass value, so the four rankers cannot differ in pass rate by construction (V2:50). Adherence uses the product key verdict (FB-068), which can raise every ranker's rate equally.
- E13 reads the regenerated corpus (X38), a new sample from a later build; it is not the original record and is not pooled with it. The claude-tools arm covers seed 7 only. The census was known before the analysis. Files of the accidental partial MG-375 run are not used (deviation 25).
- E14 uses a scripted mock with zero transport; it says nothing about real provider behaviour. The ten repeats per cell are a determinism check, not trials.
- E15 would not count name lookups (DNS), because a system service makes them, not the program. It polls endpoints every 100 ms, so a connection shorter than that can be missed; there is no packet capture. A zero count therefore bounds only connections that last longer than the poll interval.
- E17 scores the section ends on the notes in memory; in main-13 and main-15 the kept MIDI files shorten 68 overlapping notes, so they differ slightly from what was scored (2026-12-23). It classifies cadences against one notes-only key per song, so a local cadence in another key reads as none, and an undefined key reads C major (FB-068). A half cadence counts the same as an authentic one; subtype counts are given beside the rate. The cadence checker is product code, and only the melody engine is varied (known since 2026-12-23: 17 of the 24 plans name no melody engine for the lead).
- E26's bundle holds only the entries that ran (E43 and E63 are absent). The build itself is not byte-reproducible, so the identity shown is of the content, not of a rebuild.
- E29 scores satisfaction with the product's notes-only key and a chord-fit check against the engine's own chord map; the fit judges a note by its onset chord, and the 0.5 pass line is uncalibrated. The key verdict reads C major on empty or flat input (FB-068). There is no independent satisfaction scorer.
- E31's primary is not estimable because no command measures cross-track motif links; it keeps p = 1 in the Holm family. Arms B and C are identical by construction.
- E32 reports part 1 only; part 2 cannot be measured on the evidence build (deviation 29). One registered song was looked at by hand before the run (deviation 27). The guard cannot separate a shared song bible from a near-duplicate.
- E34 uses a scripted attacker mock; it is a property check, not a model result. In 60 of the 240 cases it could not have shown a failure (2026-12-23).
- E35's label "invalid" comes from a C++ checker inside the program, written from the schema rules alone, not from the registered separate Python one; error codes per refusal and the older baseline (MG-199) could not be measured (2026-12-23). Its rate covers fuzzed cells only; not-applicable and incomplete cells are named, including `song.propose_change` on the in-app path. Tools outside the audited census are not covered.
- E36 uses deterministic mocks; seed repeats are not trials and the result is not a model result. The section case renames a locked section; it does not touch its notes (2026-12-23).
- E39 covers 8 of the 17 primaries. Sign agreement across specifications does not test whether a source's measure is valid; each source's measurement caveats carry over.
- E41 checks metrics against relations declared in advance. One of them, velocity scaling, is not in the registered list; 114 of the 898 relations and 6 of the 8 violations come from it. The control that must fail is one built into the program, not the registered random change of pitches (2026-12-23). The accent_alignment cell under velocity x0.82 was known to be wrong before the run (its formula scales with velocity), so its failure is a declaration error. Key-relative cells assume the key moves with the notes, which does not hold when the key is estimated from notes. Many sub-beat and section-reorder cells are undeclared and not tested. 113 respelling cells compare a song with itself (2026-12-23). The registered part on 24 songs x 3 seeds was not run: the command takes no song. The engine results were read from the stored tables of the program's own tests, not measured in the run (2026-12-23).
- E42 measures the offline parser only. Its length and section count are always 20 bars and 4 sections, and it never reads a metre written in words (2026-12-23). Paper v1 found the template prose regular for tempo, key, metre and length, and saw silent genre fallback (deviations 6 and 12).
- E43 was not run (holdout sealed). This window gives no per-metric construct-sensitivity evidence; metric cards can cover relations and redundancy only. E43 keeps p = 1 in the Holm family.
- E44's effective number of metrics includes metrics that score a known default on missing input (for example energy_arc_fit 0.5 on a flat plan and role_separation 1.0 for one track), which moves the correlations. Two melody-line rules feed different families. Construct labels are self-declared.
- E46 could not have measured four registered parts on this build even without the void: memory per cell, the point at 160 bars and 8 tracks, default against all metrics, and the 24 songs (2026-12-23). It timed one host with no load control, in a quiet window with process snapshots at start and end.
- E47's critic still named 161 of the 213 found places after the fault was removed; the registration lists that as contrary without a number, so C04-R3 is narrowed (2026-12-23). Places named per kind of fault, with 95% Wilson intervals: notes off the key 48 of 48 [0.926, 1.0], bass notes outside the chord 47 of 48 [0.891, 0.996], inserted leaps 42 of 45 [0.821, 0.977], flattened velocity 32 of 48 [0.525, 0.783], density spikes 23 of 48 [0.345, 0.617], register collisions 21 of 46 [0.322, 0.598]. The random baseline is the exact expected value of each pair, not the registered 1,000 shuffles, which would only estimate it. The critic is deterministic, and two of its 288 registered pairs were scored by a product test before the run; those logs were not read (deviation 31). Its six metrics hardly react to the planted register collisions (whole octaves), so 46 of the 283 pairs say little about finding a fault (2026-12-23).
- E48's statements were generated from templates with labels by construction. Stage 2 reads the regenerated critique corpus, a new sample.
- E49 did not measure four registered side results: the expected error per class, the stability of messages, time against input size, and shortened failing inputs. Its upper bound uses the rule of three, which the registration uses in its text but does not list as a method; the runner marks this as a major deviation (2026-12-23). It bounds each analysis call at 3600 s; a call that times out is counted and listed as an exclusion. Some registered fuzz seeds were used in development runs with no statistic kept (deviation 26, D16).
- E50 uses a mechanical repairer; the result is a mechanism result, never a model result. 31 of its 83 codes rest on one item, and only the 3 codes whose hint reads "did you mean X?" could change (2026-12-23).
- E51 reports agreement between product and reference checkers, which is not accuracy. On whole songs it compared 15 of 72 versions (5 of 24 songs); the program refused the others (2026-12-23). Two known label defects and two planted agreement cases are not yet covered by tests (deviation 26, D18); the affected rules are named.
- E52 measures the notes-only estimator as shipped. When the input gives no key evidence it returns C major with `defined = false` (FB-068); such reads are counted and listed. Accuracy is reported by mode, since the estimator leans to the major reading on third-poor material (FB-029). The tritone case and the Albrecht-Shanahan arm were not run.
- In E56 'claude-tools' means tools were offered; the share of cells that called a tool is reported beside the result as an unregistered description, or is not reported. The claude-tools arm covers seed 7 only. Adherence uses the product key verdict, which passes a C major target on empty or flat input (FB-068), and reads only the first tempo and metre. The data are the regenerated corpus, a new sample.
- E57 scores the realised key with the product's notes-only estimate. It passes a C major target on empty or flat input (FB-068) and leans to the major mode on third-poor material, which can overcount mode misses (FB-029). The A1 and A2 secondaries carry a known realisation miss: P001's D minor plan sounds a raised third (FB-028). The claude-tools arm has no seed-2026 cells. The data are the regenerated corpus.
- E58 recompiles the accepted plans of the regenerated corpus, not X8's 183. Two of its four registered causes (export format version, engine version) cannot be tested on this build, with or without the lost files. Those plans were made on builds later than X8's, so the build distance differs and the count is not comparable with X8.
- E59 scores songs and controls after one SMF import. The registered permutation test was not computed, because no validated method was available; the list of ten further metrics was fixed by a ruling of 2026-12-06, before the run. On that route the weight-profile composite C_W renormalises over the metrics that stay known, so items with and without section markers can be scored on different weight sets. On constructed fixtures a struck chord scores 0.80 and an arpeggio loop 0.75. energy_arc_fit reads a known 0.5 on imported songs, a single track gets role_separation 1.0, and the default progressive_trance profile gives syncopation zero weight. This composite is not E09's fitness composite, and none of its metrics has an independent port.
- E60's refusal rate of 1.0 is a design property, not a measured rate. All its edits use one command, `studio edit apply`. Cases run in sequence inside 8 workspaces; the workspace-level bound is given beside the case-level one.
- E63 was not run (holdout sealed) and keeps p = 1 in the Holm family. A later run would inherit the key-verdict caveat (FB-068).
- E64 sets the first plan-to-SMF crossing apart as format loss. A move counts as such when the value becomes unknown, or when a search for set words in the metric's description finds the chord map or the section plan as an input (rule of 2026-12-06, before the run). Some metrics do not become unknown on that crossing: planned energy and tension return as a default 0.5, modal keys are approximated, roles are re-inferred and overlaps are resolved. Each such metric is named in the format-loss list or as a move, never in both.
- E65 uses one seed per preset and brief. It reads the preset that the program reports, and the program sets its notice by the same comparison, so the count of silent fallbacks could not differ from 0; adherence is scored by product code.

### 5.4 Offline execution order and start condition

This section comes from [../research-review-audit/rc1-disclosure-register.md](../research-review-audit/rc1-disclosure-register.md), last
sections (research rulings of 2026-12-09 evening), and the hand-over record in
[v2/rp031-stage1-commands.md](v2/rp031-stage1-commands.md). It gives run conditions, not outcomes.

- **Entries to run: 40.** These are the 42 entries without E43 and E63, which are registered not_run (section 5.5).
- **Checks first.** Two checks run before any entry. The files of the bin-root (the frozen program folder) are hashed again and compared with manifest cddd8b152, and the X38 `MANIFEST.sha256` is checked.
  A mismatch stops the run.
- **Start condition in force.** The owner first said "have the offline runs wait until after the paid runs". Later
  the same evening the owner replaced it: "do all the offline runs except the 2 wuiet ones, in tandem with the midi
  runs". The PM and research read "the 2 quiet ones" as the five quiet-window entries. So the 35 non-quiet entries run
  beside the paid MIDI lane (and the supplement blocks), whichever paid line is running at that time.
- **Order of the 35 non-quiet entries.** They run in the order of the matrix in frozen.json. E26 runs last among them. Each operator line
  names the paid line that runs at the same time and gives the number of active agents (rule B, for E13 and E26).
- **Quiet window (rule D).** E06, E29, E41, E46 and E49 run after the other 35, in matrix order, in one quiet window:
  no paid line in flight, no gate, no build and no agents. Each runs in its own fresh process and output folder. The
  lead first confirms that no input list names an rc1/offline path. The window opens in a hand-over gap after
  research reports "research quiet". A broken window is disclosed, never rerun.
- **Binary.** Every RC1 operator line records the sha256 of the program file (the binary) that it ran. It must match the frozen bin-root manifest
  cddd8b152. No offline entry uses the unfrozen MIDI-lane build (deviation item 37).
- **QW1, disclosure line** (operator record and the K-QW sheets): "The five quiet-window entries (E06, E29, E41, E46, E49)
  ran consecutively in one quiet window after the other 35 entries, not in frozen.json matrix order. Order changed
  execution timing only; inputs, binaries and parameters were unchanged. The other 35 entries ran beside the paid MIDI
  lane; each operator line names the concurrent paid line."
  - *Note on QW1, 2026-12-12 (what the operator log shows; the committed text above is unchanged).*
    - True: the five ran consecutively, in matrix order, in one window, with no paid request sent in it. E06
      03:17:50-03:41:06, E29 03:41:07-04:13:21, E41 04:13:23-04:14:32, E46 04:14:34-04:54:53, E49 04:54:55-04:55:49 EST,
      Saturday 2026-12-12 (op.log:136, 139, 142, 145, 148).
    - The window was planned for Sunday 2026-12-13, right after the last paid line. The owner moved it overnight on
      2026-12-11 (rulings §166). It ran early, 00:36:50-04:55:49 EST on 2026-12-12 (op.log:114, 149).
    - Six runs were in the window, not five: E15 attempt 4 ran first, 00:36:52-03:17:48 (op.log:132).
    - "After the other 35 entries" does not hold for three of them. E15 attempt 4 was inside the window. E39's run of
      record came after it (04:56:08-04:56:12). E26 never ran.
    - The window was broken during E15 attempt 4 only: engineering gates, builds and tests ran 00:46-02:40 EST (deviation
      item 65). None of the five had started. At each start the driver found 0 compiler or test processes and no gate.
    - "Beside the paid MIDI lane" does not hold for every one of the 35, and the operator lines do not name the
      concurrent line reliably (I22 and I41 below).
  - *K-QW cut counts.* E41: 0 calls excluded by the 3600 s TIMEOUT (`exclusions` 0). E49: 0 (`exclusions` 0, `timeouts` 0).
    The other quiet-window entries have no such guard. E46 is void because bench stages failed (`mgl.arr.too_many_tracks`), not because of time.
  - *Research in the window.* No record was found of the "research quiet" message that checklist step XC-01 asks for, so
    this file does not claim that one was sent.
- **Planned reproduction (after the runs).** Order set by the owner on 2026-12-09: Windows, then
  Linux, then macOS; on 2026-12-12 the owner put Linux first (deviation item 70). Each step is reviewed by research before the next one starts. Step W, "same-host recomputation
  (Windows, same frozen binaries)", recomputes every reported RC1 number from the stored outputs with the frozen
  bin-root binaries (manifest `cddd8b152`). It makes no paid calls and requires exact equality (deviation item 40,
  `eaaf3d76d`). It is a repeatability check, not an independent reproduction. Linux Track A is "same host, same
  commit, alternate OS and toolchain (Linux under WSL2)" (deviation item 38, `8d24fd057`). Its parts are A-L1 (dev
  fixtures), A-L2 (recompute from stored outputs) and A-L3 (offline re-execution of the RC1 offline entries), under
  the REV-13 section 4 tolerances. It is not independent. The macOS step is "A-ind (macOS arm64): independent host,
  cross-platform, same project team" (deviation item 39, `cb74b0013`). It is the first part on an independent host, but not the work of an
  independent group. It uses an unpatched `macos-appleclang-release` build and tolerances for a different CPU architecture. If a
  platform patch is needed, its parts are reported as "not reproduced (platform patch needed)". Track B is retired, and
  the earlier Windows parts A2 and A3 are dropped. The Linux step was reviewed on 2026-12-15 (rulings §257); its outcome is in technical report Section 11.1. The Windows and macOS steps have not started.
  Plan: `docs/lab/research-review-audit/rev13-reproduction-plan.md` (REV-13). Commands:
  `docs/lab/research-review-audit/trackA-commands.md` (in preparation).

### 5.4.1 Committed disclosure lines for the offline entries (XC-23, XC-37)

Each line is quoted as committed, once. Where it does not fit what happened, the text stays and a dated note gives the
facts. Text ids, evidence and status: [../research-review-audit/xc23-24-checks.md](../research-review-audit/xc23-24-checks.md).
The wrapper line for the offline entries is RP2 in section 6.5.

Execution root (register commits 28a1a91db, 3be1cd888, a56c25158 and 201714302):

- **OX1** (28a1a91db; covers the 39 entries that were invoked): "The offline entries ran with --root = a fresh
  detached worktree at 3190b5597 (rc1-exec), not the freeze worktree. The bin-root, recorded relative to --root, was
  reached through a directory junction to the frozen bin-root folder (no copy; bytes checked against cddd8b152). The
  freeze worktree was left untouched."
  - *Note, 2026-12-12.* Superseded by OX5 for the runs of record. Only E15's second attempt used rc1-exec as --root,
    and it was refused with nothing run (op.log:12). The junction, the bytes check and the untouched freeze worktree
    still apply.
- **OX2** (28a1a91db; covers the eight entries named): "E15, E04, E32, E08, E03, E31, E52 and E17 were first refused
  before execution (wrong_build; nothing ran, no result values); the refused folders are kept in Exx/ and the entries
  were run in Exx-r2/."
  - *Note, 2026-12-12.* E15's E15-r2 was refused too. Its full attempts are E15-r3 and E15-r4, both not_run. The other
    seven ran in Exx-r2/.
- **OX3** (28a1a91db; covers the same eight entries): "The operator log first recorded the refusals as rc 0
  (mg_evidence exits 0 on a refusal); a correction line records each outcome from summary.json."
  - *Note, 2026-12-12.* The correction is op.log:10 (21:10:49 EST, 2026-12-09).
- **OX4** (3be1cd888; covers rc1-exec, the root of the freeze-env compare of every entry): "evidence-build.json, which
  is not tracked at 3190b5597, was written into rc1-exec from the committed record 3b30d4a9b as raw blob bytes (sha256
  43dd397e4e4069cd4b5878128c0f9cee116407d3b1832aba50e1d581d041b869, equal to freeze-env's evidence_build_sha256; LF, 0
  CR). It lies outside the class paths scripts/ and tests/fixtures/."
- **OX5** (a56c25158; covers every entry invoked from 21:43:42 EST on 2026-12-09): "Runs of record cannot start from a
  root at exactly 3190b5597: the frozen runner reads evidence-build.json from --root and refuses an unclean tree, and
  the record exists only in the freeze-record commit 3b30d4a9b (parent 3190b5597; three added files under
  docs/lab/engineering/rounds/round6/, no build input). The offline entries therefore ran from a detached worktree at
  3b30d4a9b, so their manifests record root_head 3b30d4a9b. The pre-run freeze-env compare (contract item 9) ran with
  --root at 3190b5597, because freeze-env refuses a root whose HEAD is not source_commit. E15 was refused twice before
  execution (wrong_build, then dirty_tree) and ran as E15-r3."
  - *Note, 2026-12-12.* E15 ran twice, as E15-r3 and as E15-r4. Both ended in the same bundle write failure (zip64),
    so E15 is not_run (deviation items 65 and 69). E39's run of record used a second root at the same commit,
    3b30d4a9b (op.log:152).
- **OX5a** (201714302; covers the same runs): "In that worktree (core.autocrlf=true, as for the freeze worktree) the
  record is checked out with CRLF line endings (sha256
  053d6c96851470c178516f3d8045157d2a5cfb3568df998b87a736f6cc78ed2e); it is the 3b30d4a9b blob 43dd397e... with CRs
  added, and the runner reads it only as parsed JSON (run.cpp:423, runner_checks.cpp:460, selfcheck.cpp:206,
  registry.cpp:288, release.cpp:675). freeze-env, which hashes the record (run.cpp:268), ran at the 3190b5597 root on
  the LF bytes 43dd397e...."

Operator record and single entries (register items 22, 36, 41, 42, 54 and 57):

- **I22** (item 22; covers the offline entries with an operator line before 2026-12-11): "For offline entries run
  before the E04 pass, the operator line names the paid line running at the entry's start only. Other paid lines that
  ran during the entry are listed from room.log and the MIDI run logs. Later entries also name the paid line at their
  end."
  - *Note, 2026-12-12.* The overlap list by paid line is now in xc23-24-checks.md, section 3, from the dispatch times
    in the wire logs. E04, the one later entry with an end line, names a T2 row of 2026-12-10 there, which is stale:
    the wire logs show P1 and P3-34 sends in its window.
- **I41** (item 41; covers the offline entries run on 2026-12-10): "The operator log's concurrency field repeats one
  start-time value for entries run on 2026-12-10. The paid lines that ran during each entry are taken from room.log
  and the MIDI run logs, not from that field."
  - *Note, 2026-12-12.* E04's line of 2026-12-11 repeats the same value. So does the "agents active: 6" field, also on
    the six quiet-window lines. No record was found of the real number of agents during the quiet window, so none is
    claimed.
- **I54** (item 54; covers E02, E03, E08, E17, E31 and E42): "RR-1 runs as two seed lines (31, then 32) after its
  whole-bench dry run was refused before any send; the owner approved the split. During a status snapshot, a research
  agent displayed the outcome field of six frozen offline entries; the values were not reproduced and not seen by the
  research lead."
  - *Note, 2026-12-12.* Only the second sentence concerns these entries. RR-1 is a later exploratory line, not an RC1
    line.
- **I36** (item 36; covers E52): "E52 is not_run: its registered validity guard refused the cluster bootstrap because
  the data have fewer clusters than the method's validated minimum. This is a design finding (the entry was
  under-clustered for its registered method). No estimate is reported."
- **I42** (item 42 of the register, not deviation item 42; covers E31): "E31's primary and its link-based secondaries
  have no source on the frozen build (the album links command does not exist there), as declared before the run; E31
  keeps p = 1 in its Holm family. Arm A's order-percentile secondary has no source in any cell, because the entry
  script passed the wrong run reference to `auto log`, a fault on record before the freeze (minor deviation).
  Neighbouring briefs share 5 of 6 songs (minor deviation). Arms B and C are equal by construction, so the registered
  B vs C contrast cannot be computed (material deviation). Claim C18 is not evaluated in RC1."
- **I57** (item 57; covers E44): "E44 is not_run of record: its analysis step timed out at the 900 s bound under load.
  An analysis-only rerun on the recorded calls, with the identical command and bound, was approved by the owner and is
  reported beside the not_run, never in its place."
  - *Note, 2026-12-12.* The step timed out twice at the same 900 s bound: first in the run of record, with builds and
    a paid line running, and again in the analysis-only rerun, with no build load (op.log:67; rulings §79 and §180).
    The cause is not established. The words "under load" above describe the conditions of the first run, not a cause.

### 5.5 E43 and E63: registered not_run

E43 (MG-800, family C13-R1) and E63 (MG-817, family C01-R3) need the sealed holdout. The owner ruled that the holdout
stays sealed (OD-R8-1). Both are registered not_run before the runs. Each keeps its place in its Holm family and in
the round-level m = 17, with p = 1 (rule 5 of section 2). They have no result of any kind, and nothing is inferred
from them (rule 12). Their status is confirmed from the run list when the inventory is closed. No other field of their
rows is filled.

### 5.6 Inputs already seen before the run, per entry

Written 2026-12-12, after the runs. For each of the 42 entries it lists which inputs had been seen in an earlier
study or in development. Sources: `../research-review-audit/rc1-disclosure-register.md` (codes K-EXP and K-COR),
`deviations.md` (item n), `v2/deviation-log.md` (V2:n) and the registrations in `../round6/experiments-r6.md`; MAT
is the register's own citation of the readiness matrix. "None recorded" means that these sources name no earlier
use. It does not show that there was none.

- **The 24-song set and its 24 briefs** (R6-004) were written for these entries. Most entries share them, so their
  results are not independent of each other.
- **Recorded plans** come from earlier studies (MG-286, MG-375 and MG-642), were examined by X8, and were regenerated as the X38
  corpus after the originals were lost. RC1 read none of them (item 42).
- **The tuning briefs P001-P030** are used by the paid lines (RP-031 and the supplement, section 6). Earlier studies
  (MG-286, X8 and X38) used the same 30 briefs, so the paid results are not on unseen briefs.
- **Planted sets** are built from the 24-song set by project code. Only the uses in the table are recorded as seen
  before.

| Entry | Inputs | Seen before the run | Source, and whether RC1 read it |
|---|---|---|---|
| E01 | engine fixtures; 24-song set | none recorded | - |
| E02 | 24 fixture plans of the 24-brief set; recorded plans (S1, S2) | Recorded plans: X8 had counted their parts; no ablation contrast had been computed. Findings on the entry were written before the run | not read (item 42); V2:34; registration |
| E03 | 24-song set | none recorded | - |
| E04 | planted copies in the 24-song set; model-written songs as one negative source | 1 of 672 planted copies was checked by a product test on every test run; the model-written songs are recorded plans | item 28; recorded songs not read (item 42) |
| E05 | seeded faults in the 24-song set | none recorded | - |
| E06 | edit pairs drawn from the 24-song set | none recorded | - |
| E07 | engine fixtures; 24-song set; recorded plans | Recorded plans: read by X8, and the same export path by X5 | not read (item 42); registration |
| E08 | scripted histories | none recorded | - |
| E09 | 24-brief set | none recorded | - |
| E10 | 24-song set | none recorded | - |
| E11 | pools made from the 24-song set | none recorded | - |
| E13 | recorded provider calls (X38 corpus) | The corpus and its census were known before the analysis | not read, not estimable (items 23, 42); MAT:29 |
| E14 | scripted fault cells | none recorded | - |
| E15 | 24-brief set | none recorded | - |
| E17 | 24-song set | The seam metric contract changed after work on the boundary-aware engine had started | V2:30 |
| E26 | the other entries' records | Never started | item 54 |
| E29 | 24-brief set; recorded plans | Recorded plans; the wording of one guard was cited before the run | recorded plans not read (item 42); V2:26 |
| E31 | 24 album briefs | The album loop ran 30 times on the registered brief clean-4; only exit codes were seen | item 30 |
| E32 | planted copies in the 24-song set; album briefs | One registered song (main-01) was looked at by hand at the default threshold; the album loop ran on clean-4. The two song folds are those of E04 | items 27, 30; registration |
| E34 | constructed planted cases | none recorded | - |
| E35 | generated tool inputs | Its comparison baseline is an older set of seeded cases (MG-199) | registration |
| E36 | scripted role cases | none recorded | - |
| E39 | stored raw data of other RC1 entries | By design: it reads results that already existed (E02, E10, E17, E47, E50) | items 52, 54 |
| E41 | 24-song set; generated cases | No input. One declared relation was known to be wrong before the run | register, E41 row |
| E42 | paraphrases of the 24-brief set | none recorded | - |
| E43 | not run, `holdout_sealed` | - | - |
| E44 | 24-song set; recorded plans | Recorded plans: read by X8 | not read (item 42); not run of record |
| E46 | size grid; 24-song set | none recorded | - |
| E47 | planted faults in the 24-song set | 2 of 288 pairs were scored and printed by a product test; the logs were not read | item 31 |
| E48 | 600 template statements; stored critiques (MG-642) | Stored critiques: regenerated items from an earlier study | stored part not run (items 23, 42) |
| E49 | generated MGL; 24-song set; stored older MGL as seeds | Some registered fuzz seeds were used in development; no statistic kept | item 26 (D16) |
| E50 | seeded errors in the 24-song set; errors mined from earlier recorded attempts | Mined errors come from earlier recorded attempts (2 codes marked as mined in the result file) | registration; E50-r2 `result.json` |
| E51 | planted passages; 24-song set | The authors of the product checker had seen the reading decisions of the reference checker; exposed locations are reported apart | V2:15 |
| E52 | planted passages | As E51, for the key finder | V2:15; not run of record |
| E56 | recorded plans on the tuning briefs P001-P030 (X38 corpus) | All units: X8 had examined them, and the pooled counts were known | not read, not estimable (items 23, 42); MAT:52 |
| E57 | as E56 | All units, as E56 | not read, not estimable (items 23, 42) |
| E58 | as E56 | All units, as E56 | not read, not estimable (items 23, 42); MAT:52, :54 |
| E59 | 24-song set; trivial controls; recorded plans | Recorded plans: from an earlier study | not read (item 42) |
| E60 | planted edit cases | none recorded | - |
| E63 | not run, `holdout_sealed` | - | - |
| E64 | 24-song set; three perturbations | No input (its songs replace the one preset X6 used). Details of the perturbations were fixed before the run, after registration | V2:40; registration |
| E65 | 24-brief set over the genre presets | none recorded | - |

### 5.7 Paid lanes that were sending while an offline entry ran

This list was made on 2026-12-12, after the runs, because the operator log names a paid line only at an entry's start (and repeats
one old value from 2026-12-09 21:37). The run windows are the start and end times of the 50 run lines in
`rc1/offline/operator.log`. The times of the paid lanes are those of every Claude request or answer (`utc`) in the `wire*.jsonl` files of
the private results repository (commit 2dcf0545b), moved to EST. A lane is listed when at least one of its requests
or answers falls inside the window. The reserve build also has wire logs (records of requests) made with a mock provider. They sent nothing and are left out. Times are
EST, December 2026; run-line names are those of the log.

The list shows overlap in time only. It does not show that a lane slowed an entry. "None" means that no request or
answer time falls inside the window; in a window of a few seconds a lane could still have had one request open.
Builds and agents on the machine are not covered. 38 of the 50 windows overlap a paid lane. The six windows from
2026-12-12 00:36 (the quiet window and its E15 attempt) and E39-r3 after them have none.

| Run line | Start | End | Paid lanes sending |
|---|---|---|---|
| E15 | 12-09 21:09:26 | 12-09 21:09:28 | RP-031 stage 2 |
| E04 | 12-09 21:09:29 | 12-09 21:09:31 | RP-031 stage 2 |
| E32 | 12-09 21:09:32 | 12-09 21:09:35 | RP-031 stage 2 |
| E08 | 12-09 21:09:35 | 12-09 21:09:38 | none |
| E03 | 12-09 21:09:39 | 12-09 21:09:42 | RP-031 stage 2 |
| E31 | 12-09 21:09:42 | 12-09 21:09:45 | RP-031 stage 2 |
| E52 | 12-09 21:09:46 | 12-09 21:09:48 | RP-031 stage 2 |
| E17 | 12-09 21:09:49 | 12-09 21:09:51 | none |
| E15-r2 | 12-09 21:37:35 | 12-09 21:37:38 | none |
| E15-r3 | 12-09 21:44:23 | 12-10 01:00:26 | M0, M1, R-1, R-2, R-3, RP-031 stage 2 |
| E32-r2 | 12-10 01:00:27 | 12-10 01:07:50 | M1 |
| E08-r2 | 12-10 08:51:35 | 12-10 09:13:31 | M4 |
| E03-r2 | 12-10 09:13:31 | 12-10 09:43:01 | M4 |
| E31-r2 | 12-10 09:43:02 | 12-10 09:52:57 | M4, T1b-L1 |
| E52-r2 | 12-10 09:52:58 | 12-10 11:29:54 | T1b-L1, T2 |
| E17-r2 | 12-10 11:30:22 | 12-10 11:37:14 | T2 |
| E42-r2 | 12-10 11:37:15 | 12-10 11:37:42 | T2 |
| E02-r2 | 12-10 11:37:42 | 12-10 11:43:59 | T2 |
| E44-r2 | 12-10 11:44:00 | 12-10 12:03:33 | M6a, M6b, T2 |
| E51-r2 | 12-10 12:11:52 | 12-10 12:22:32 | M6b |
| E50-r2 | 12-10 12:22:32 | 12-10 12:34:59 | M6b |
| E05-r2 | 12-10 12:35:00 | 12-10 12:37:46 | M6b |
| E48-r2 | 12-10 12:37:47 | 12-10 12:41:04 | O |
| E57-r2 | 12-10 12:41:05 | 12-10 12:41:08 | none |
| E10-r2 | 12-10 12:41:09 | 12-10 12:42:10 | O |
| E13-r2 | 12-10 13:21:12 | 12-10 13:21:14 | none |
| E01-r2 | 12-10 13:21:14 | 12-10 13:27:03 | O, RR-1a, RR-1b |
| E64-r2 | 12-10 13:27:03 | 12-10 13:29:13 | O, RR-1b |
| E14-r2 | 12-10 13:29:13 | 12-10 13:29:15 | RR-1b |
| E60-r2 | 12-10 13:29:16 | 12-10 13:30:04 | O, RR-1b |
| E59-r2 | 12-10 13:30:04 | 12-10 13:31:28 | O, RR-1b |
| E47-r2 | 12-10 13:31:28 | 12-10 13:32:24 | O, RR-1b |
| E36-r2 | 12-10 13:32:25 | 12-10 13:32:32 | O, RR-1b |
| E58-r2 | 12-10 13:32:32 | 12-10 13:32:35 | O |
| E34-r2 | 12-10 13:32:36 | 12-10 13:32:39 | O |
| E56-r2 | 12-10 13:32:40 | 12-10 13:32:42 | O, RR-1b |
| E09-r2 | 12-10 13:32:43 | 12-10 13:35:26 | O, RR-1b |
| E07-r2 | 12-10 13:35:26 | 12-10 13:36:09 | O, RR-1b |
| E65-r2 | 12-10 13:36:09 | 12-10 13:40:42 | O, RR-1b |
| E11-r2 | 12-10 13:40:42 | 12-10 13:41:53 | O, RR-1b |
| E35-r2 | 12-10 13:41:54 | 12-10 13:41:57 | RR-1b |
| E39-r2 | 12-10 13:41:58 | 12-10 15:06:30 | O, P1, RR-1b, T1b-L2 |
| E04-r2 | 12-11 09:22:10 | 12-11 09:31:55 | P1, P3-34 |
| E15-r4 | 12-12 00:36:52 | 12-12 03:17:48 | none |
| E06-r2 | 12-12 03:17:50 | 12-12 03:41:06 | none |
| E29-r2 | 12-12 03:41:07 | 12-12 04:13:21 | none |
| E41-r2 | 12-12 04:13:23 | 12-12 04:14:32 | none |
| E46-r2 | 12-12 04:14:34 | 12-12 04:54:53 | none |
| E49-r2 | 12-12 04:54:55 | 12-12 04:55:49 | none |
| E39-r3 | 12-12 04:56:08 | 12-12 04:56:12 | none |

---

## 6. RC1 paid work (not registered Round 6 entries)

Sections 6.1-6.3 cover the two registered paid lines, RP-031 stage 1 and paid supplement stage 2. (A paid line is a planned series of runs that send paid requests.) Neither is one of
the 42 entries. Both are exploratory by the owner's ruling of 2026-12-09. Neither changes a claim, and neither joins the
17-primary family (the main tests that are corrected together). The pinned versions and hashes come from `rp031-report-v2.md` section 2. Section 6.5 adds the RC1 exploratory supplement (item 36).
Section 6.6 records the decision to use research money for the MIDI lane, which is not evidence (item 37). Paid lines and offline entries share
the machine. The order of the offline entries is in section 5.4.

### 6.1 Registered fields

| Field | RP-031 stage 1 | Paid supplement stage 2 |
|---|---|---|
| Registered text | `v2/rp031-protocol.md`, sha256 f84834c571e35f10b14fccb6f9ede7e549fdb60eb8f540718ebd0c3b01ddd80c | `v2/paid-supplement-draft.md`, sha256 cbab5b650109fbd698444259269b3ab53cec83192a3435de0a36e3321a57138b |
| Build | Freeze commit 3190b5597; route `mg_qt_tests.exe real_validation` sha256 379ee27670b00a1c5a4f3a5a7b975aa7100b87c2ead18271a77935de61eeb741 (manifest cddd8b152) | Same |
| Model | `claude-opus-5-5`, pinned (DEV 35), effort medium, timeout 600 s (DEV 32) | Same |
| Briefs (unit) | P001-P006 of `tuning.json` (development set) | P001-P030 (n = 30, the registered cap; the n rule can only lower it, DEV 33) |
| Arms | A one-shot, B plan with tools (one `bench` call), C plan-first `aisong` (admitted on measured cost, DEV 34), D k = 10 one-shot plans per brief, R offline A0 (0 USD) | A, B, C, D, R; plus C2 (second arm C sample, P001-P030) and var-A (3 extra arm A samples, seeds 2-4) |
| Engine seeds | 5 per plan (1-5), averaged into the cell | Same |
| Outcome | Brief adherence by the E63 rule on realised notes; descriptive only, no p | Same; Holm family m = 3 (C vs A, C vs B, C vs D), one-sided exact Wilcoxon, reported as exploratory |
| Cap | Research share at start plus 40.00 USD | `--cap 499.00` (500 share less the 1.00 margin) |
| Hard stop | Sat 2026-12-12 23:59 EST | Same |
| Deviation items | DEV 32, 33, 34, 35; rulings R0-R7 (`rp031-report-v2.md` section 8) | Same |
| Custody | Raw outputs in the private results repository; this repository keeps run ids, paths and sha256 only | Same |

### 6.2 Planned cells (from the registered texts and rulings)

| Arm | Stage 1 planned | Stage 2 planned (n = 30) | Unit of the cell |
|---|---|---|---|
| A | 6 | 30 (stage 1 replayed into the N = 30 folders) | brief |
| B | 6 | 30 (as A) | brief |
| C | 6 (P001-P006) | 24 new (P007-P030); 30 with stage 1 | brief |
| D | 6 briefs x 10 plans | 30 briefs x 10 plans | brief (one selected plan) |
| C2 | - | 30 | brief, descriptive |
| var-A | - | 90 (30 briefs x 3) | brief, descriptive |
| R | 6 | 30 | brief, for context only, 0 USD |

### 6.3 Outcome fields (filled 2026-12-12 from the run folders; XC-09)

| Line | Status | Briefs complete of planned | Cells ok | Failed (ITT) | Uncertain, not resent | Not started (room or cap) | Refused before dispatch | Requests sent | Charged USD | C2 provenance | Effective n | Run ids | result.json sha256 | index.csv sha256 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| RP-031 stage 1 | ended clean (C P006 18:13 EST 12-09; stage2/room.log continues) | 6 of 6 | 28 (A 5 of 6, B 0 of 6, C 6 of 6, D 17 of 60 plans) | 50 (A 1 mgl.harm.cadence_mismatch; B 6 tool.loop_limit; D 43: mgl.parse.unexpected_token 23, mgl.sem.unknown_reference 12, mgl.arr.unknown_instrument 5, other mgl codes 3) | 0 | 0 | 2 (step 1 connect: keyfile.path_empty, 0 requests; C P001 attempt 1: usage refusal before dispatch, rc 2, 0 requests; attempts.md rows 1 and 4) | 228 | 9.235848 | pass (XC-07) | 6 | stage1/02-ab, 03-d, 04-c-P001..P006 | 02-ab fa0b161ec97e04e4816867ddd5ea59a65c3ab66b4d57e76da3c574669911e690; 03-d e50b42be2093929c0900e59511e68df64ae482f51ee2b3170268f91b222ab2a2; C folders in xc08-10-checks.md | 23eb68566023f6c3fe955a51e4828ce63507c1787a64683559e0fd8f94fd084c |
| Supplement stage 2 | ended clean ("VAR DONE" 22:18:02 EST 12-09, stage2/room.log:256) | 30 of 30 | 170 (A 13 of 30, B 0 of 30, C 28 of 30 incl. stage 1 P001-P006, D 59 of 300 plans, C2 26 of 30, var-A 44 of 90) | 340 (A 17, B 30 tool.loop_limit, C 2: c-P011 mgl.parse.unexpected_token, c-P025 lint.range.role_gate; D 241; C2 4: c2-P001 and c2-P025 mgl.parse.unexpected_token, c2-P009 and c2-P021 mgl.arr.unknown_instrument; var-A 46) | 0 | 0 | 0 (replay_refused 0, refused_by_cap 0 in every result.json) | 1650 | 61.840040 | pass (XC-07) | 30 | stage2/b2..b5-ab, b2..b5-d, c-P007..P030, c2-P001..P030, var-a (63 folders) | b5-ab f922fb7711312e36194e7b9fd7b9b03f52e997e9395783a7b4853a828135582e; b5-d cf453870438360a616be3e34198dd79f833b77ad4040a8c865f8e31822639b41; var-a 1b70545c4df36fc30313c7ba3f21bf60e437c4d8434d9b653c67a014995eb18b | c0042ecd2317a10cda2645e351ff0c8f881aa3b1a81a665d2ccbe6ba7f660399 |

Totals: 30 of 30 briefs and 510 cells (170 ok, 340 failed). Stage 2's `b5-ab` and `b5-d` tables already hold the stage 1
briefs P001-P006, so stage 1's 28 ok and 50 failed cells are already part of these numbers and are not added again. Requests and cost
are added: requests 1878 (228 + 1650); charged 71.075888 (9.235848 + 61.840040), all billed, 0 booked.
There was no uncertain request, and nothing was sent again. (Corrected 2026-12-12; rulings §183.) Arm R (offline A0, 0 USD) has no folder under `rp031/` in the results repository.
It is for context only, was produced offline in XC-13 and is counted nowhere (rulings §177). Failed cells are counted by intention to treat (ITT): they stay in the total as failures. A "C" failure is a refused plan, with no song and no
fallback. The stage 2 bench folders are cumulative: each one also holds the earlier briefs (b5 holds all 30 briefs, with earlier answers replayed, not resent).

The cells, costs, validity and adherence of each arm go in `rp031-report-v2.md` tables T1-T7. The Qwen part of the study is not part of this
release (ruling 50ee0f937). That is not a failure and not an exclusion.

### 6.4 Related run outside RC1

The X38 regeneration (deviation items 23-25) reran the 30 tuning prompts before the freeze, on builds 6d4cc7969 and
17c4a82bd. It is not an RC1 entry. By registration it is the input of E13, E56, E57, E58 and of the parts with recorded plans
in E02, E04, E07, E29, E44 and E59. In RC1 those entries ran without it (deviation item 42, section 5.1). It is a new sample, not the original record (REV-04 section 5). Its counts are not given here.

### 6.5 RC1 exploratory supplement (research share; deviation item 36)

The supplement is not one of the 42 entries and not part of the registered RP-031 or paid-supplement plans. It is exploratory. It has no p values
and no tests. Nothing in it joins the registered Holm family (C vs A, C vs B, C vs D; m = 3) or the 17-primary family.
Nothing in it changes the grade of a claim. Its results are reported apart from the registered cells and are never pooled into a registered
estimate.

| Field | Value |
|---|---|
| Protocol | [../research-review-audit/rc1-supplement-spend-plan.md](../research-review-audit/rc1-supplement-spend-plan.md) at 943095e2f, blob sha256 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205 (re-checked for this merge with `git show 943095e2f:<path> \| sha256sum`) |
| Recorded | In `v2/rp031-stage1-commands.md` at fe52db931, before any supplement call; deviation item 36 |
| Owner decision | "Full ranked package (Recommended)" (PM session, 2026-12-09 evening); deviation entry approved about 20:10 EST ("Approve the entry (Recommended)") |
| Build, route, model | The frozen route of section 6.1 (3190b5597; `real_validation` 379ee276...); `claude-opus-5-5` pinned; `--share research`; `--timeout 600`; a fresh checkpoint for each block; `--keep-copy`; nothing resent |
| Briefs | P001-P030 of `tuning.json` only. Never the holdout and never a brief of the 400 USD study |
| Cap | `--cap S0+R0`, never above 499.00. S0 = the research money spent plus the money reserved, read from `spend-total` after stage 2 closes; R0 = min(370.00, 499.00 - S0). The 100 USD reserve is not used by the supplement |
| Cut rule | Blocks run in rank order. Before R-1 the list of included blocks is logged. It starts at the first rank and goes on for as long as the planned cost plus a 50.00 reserve fits R0. A block that fits only in part is cut to the largest n that fits, in brief order (P001 up). The effort blocks are metered: after their first 6 briefs or cells, the measured cost decides how many more may run |
| Order | One paid stream per machine. R-1, M0, R-2, M1, R-3, M2, R-4, M3, R-5, M4, R-6, M5 (R = research rank, M = engineering MIDI batch). A "lock free" line is logged at each hand-over |
| Time stops | No new bench line after Sat 2026-12-12 22:00 EST; no new aisong brief after 22:30 EST; route hard stop 23:59 EST |
| Quiet windows | No supplement line runs in a quiet window |
| Custody | Outputs under `rc1-supp/<block>` in the private results repository; this repository keeps paths and sha256 only |

Planned blocks (protocol section 3). The costs are planned at 2x the highest costs measured in stage 1:

| Rank | Block | Arm | Planned units | Unit | Planned USD |
|---|---|---|---|---|---|
| R-1 | B2-B4, extra arm B samples (seeds 2, 3, 4) | B | 90 cells | brief x sample | 21.55 |
| R-2 | Effort low and high on arm A | A | 60 cells | brief x effort | 29.66 |
| R-3 | C3, third arm C sample | C | 30 briefs | brief | 46.17 |
| R-4 | Effort low and high on arm C, order alternating by brief | C | 60 briefs | brief x effort | 138.51 |
| R-5 | D2, a second draw of plans with k = 10 (seeds 11-20), ranked offline | D | 30 briefs x 10 plans | brief (one selected plan) | 49.23 |
| R-6 | C4 tail, fourth arm C sample on P001-P015 | C | 15 briefs | brief | 23.09 |
| - | Reserve (only for cost overrun on cells already started) | - | - | - | 50.00 |
| | Total | | | | 358.20 |

Effort medium is not repeated. Its cells come from stage 1 and stage 2. Low and high run later in time than medium. So
a change at the provider over time (drift) cannot be told apart from an effect of effort (protocol disclosure). Engine seeds 6-10 offline (0 USD) are a "maybe" row. They never
replace seeds 1-5.

Outcome fields (filled 2026-12-12 from the run folders; XC-09):

| Block | Status | Units complete of planned | Cells ok | Failed (ITT) | Not started (room, cap or time) | Requests sent | Charged USD | Run ids | result.json sha256 | index.csv sha256 |
|---|---|---|---|---|---|---|---|---|---|---|
| R-1 | ended clean ("R-1 END CHECK CLEAN", room.log:10) | 90 of 90 | 0 | 89 (all tool.loop_limit). One more unit is excluded, not failed: P022 seed 2 met the key-1 usage limit (claude.invalid_request_error, HTTP 400). It was not resent and counts as missing for an operational reason (rulings §182 item 5; room.log:3, :5) | 0 | 179 | 8.584376 (8.395776 billed + 0.188600 booked) | R1-B2B4 (seg1 also in R1-B2B4-seg1-copy) | 5871a5e8966b552d322496de5bda8b62f8839a19013fd979bccad378c9238636 | 036a04d6ed01e7aa181cee0a7e1ba059b091636c8e5b9f6a7df87f95cfaf0c5e (shared) |
| R-2 | ended clean (room.log:32) | 60 of 60 (A-low 30, A-high 30; the 6 metering cells of A-high-n6 replayed into A-high, 9 answers, none resent) | 23 (low 6, high 17) | 37 (low 24, high 13; mgl codes) | 0 | 112 | 6.619792 | R2-A-low, R2-A-high-n6, R2-A-high | low c827de40c7b27766f60f3528e5f8f002321967a34792d5b93f049462388610fa; high a3abe27f22484fa0c6f1d428f118f2d9f9cc9704da85c94155d4e172826bd196; n6 355a047034a07a62a99ac017570b0d42c921f600a0b26bcf4460e62f7c44f7c8 | shared |
| R-3 | ended clean (room.log:137) | 30 of 30 | 29 (P010 counted ok: one role request got HTTP 503, not resent, 0.021040 booked; room.log:63, :66) | 1 (P017 mgl.arr.unknown_instrument) | 0 | 676 | 16.867320 (16.846280 billed + 0.021040 booked) | R3-C3-P001..P030 | per folder (xc08-10-checks.md) | shared |
| R-4 | ended clean (room.log:341) | 60 of 60 | 49 (C-low 19, C-high 30) | 11 (C-low P002, P004, P007, P013 mgl.parse.unexpected_token; P011, P012, P015, P019, P022, P023, P024 mgl.arr.unknown_instrument) | 0 | 1124 | 28.353344 | R4-Clow-P001..P030, R4-Chigh-P001..P030 | per folder | shared |
| R-5 | paid line clean (room.log:348); D1 rank offline in R5-D2-rank | 30 of 30 briefs (300 plans) | 43 plans ok; 20 briefs with at least one valid plan | 257 plans (mgl codes) | 0 | 300 | 20.195320 | R5-D2, R5-D2-rank | 3013eaefa6653fce8363688e13833a70eb691776667ae69d52922016937af7ca | shared |
| R-6 | ended clean (room.log:398) | 15 of 15 | 14 | 1 (P001 mgl.parse.unexpected_token) | 0 | 331 | 8.354504 | R6-C4-P001..P015 | per folder | shared |
| Total | all six ended clean | 285 of 285 | 135 units (0 + 23 + 29 + 49 + 20 + 14; R-5 as briefs with a valid plan) | 149 units (89 + 37 + 1 + 11 + 10 + 1), and 1 excluded (R-1) | 0 | 2722 | 88.974656 | | | |

The values of S0 and R0 and the included ranks: S0 130.396822; R0 = min(370.00, 499.00 - S0) = 368.603178; CAPS 499.00. Ranks R-1 to
R-6 were all included (308.20 + 50.00 = 358.20 <= R0). This was logged at 22:21 EST 2026-12-09, before R-1 (rc1-supp/room.log:1;
[../research-review-audit/rc1-supplement-block-checks.md](../research-review-audit/rc1-supplement-block-checks.md)).

Adherence of the blocks (descriptive, no test): [../research-review-audit/rp-paid-items.md](../research-review-audit/rp-paid-items.md) section 2.2.
The 105 checks and the spend per block: [../research-review-audit/agents-1210b/rp193-supplement-report.md](../research-review-audit/agents-1210b/rp193-supplement-report.md).

#### Committed disclosure lines for the supplement blocks (XC-23)

- **SU1** (spend plan 2.2, 943095e2f; covers R-1, R-3, R-5 and R-6): "Exploratory RC1 supplement: extra LLM samples
  per brief on arms B, C and D, chosen by a fixed balance rule before any RC1 outcome was computed. Descriptive only."
  - *Note, 2026-12-12.* This line does not cover how R-6's briefs were chosen. R-6 is rank 6 of the ranked package
    (rc1-supplement-spend-plan.md section 3, frozen at 943095e2f, 2026-12-09 20:08:26 EST): a fourth arm C sample on
    the first 15 briefs in the fixed brief order, P001-P015. They were named in the plan, not picked from results. The
    balance rule (section 2.2) stops at three samples for arm C. The plan gives no reason for the number 15. At the
    start no rank was cut (rc1-supplement-block-checks.md, fit log), so all 15 ran.
- **SU2** (spend plan 2.3, 943095e2f; covers R-2 and R-4): "Exploratory effort ablation of the registered route
  parameter (medium); low and high run after the registered study on the same 30 tuning briefs; medium cells come from
  RC1. Descriptive only; run later in time than medium, so drift is confounded with effort."
- **RP2** (runner provenance addendum; covers R-1 to R-6 and the offline entries): "From R-1, R-1 to R-6 ran through
  rv2.sh (sha256 <final>, MidiGenesis-out commit <sha>), and the offline entries through me2.sh (sha256 <x>). Each
  hashes the executable before every invocation, logs it against the cddd8b152 value (mg_qt_tests.exe 379ee276...1741;
  mg_evidence.exe 07c1b190...1c20) to a fixed log path, and refuses on a mismatch with nothing run; command lines are
  unchanged. Every block end re-hashes all 46 bin-root files."
  - *Note, 2026-12-12.* The placeholders are filled by register item 24: rv2.sh sha256
    `a7d15e0ca236026af05d42313564fc11dfdf98470e88cdc21f9b50656977f600`, me2.sh sha256
    `ba8af076b4a1e26db346b4072938fba858fc19bfddf0e949ed1ee4ef8e672cbd`, MidiGenesis-out commit dcb10585. R-1 to R-6
    have 118 hash lines and the offline lane 51, all equal to the expected value. Re-hashes 46/46 are logged at the
    ends of R-1, R-2, R-3, R-4 and R-6. For the end of R-5 no record was found, so no end check is claimed there; the
    next one is at R-6's start (05:59:10 EST, 46/46, room.log:350), 5 s after R-5's lock was freed. The offline lane
    has one, at 13:35 EST on 2026-12-12 (op.log:163).
- **I12** (register item 12; covers R-3): "A Round 8 build slot was running product tests on the same machine during
  R-3. This was allowed: Round 8 work ran in parallel with the paid lanes. A lead-script process check mistook its
  test binary for a paid process and stopped the chain for 39 s. No request was in flight and nothing was resent."
- **I17** (register item 17; covers R-5, offline rank D1): "D1 was run by a lead script after earlier attempts that
  sent nothing and whose outputs the final run overwrote. Pools were built per brief from the R-5 plans that exist. An
  rc 5 brief is recorded as 'no candidate'."
- **I55** (register item 55; covers R-1, R-2 and R-5): "While collecting process fields, a research agent tallied the
  per-cell status values of six paid folders and saw a role-result token on song end lines; neither was recorded or
  used, and the research lead has not seen them."

### 6.6 MIDI lane: owner reallocation, not evidence (deviation item 37)

The MIDI lane is engineering's series of paid batches of songs (M0-M5). It is not an RC1 entry and not evidence. Two owner directions
of 2026-12-09 add spending to it ("yes, increase the midi batches to use the leftover, its fine, spend the extra 100
on an unfrozen build if required"):
1. The part of the research share left after the RC1 exploratory supplement goes to MIDI-lane batches under `--share research`,
   labelled "MIDI lane, owner reallocation of research share 2026-12-09, not evidence". They run only after research
   releases the money, and never above the 499.00 USD research limit.
2. The 100 USD reserve, which the frozen build cannot select, is spent on MIDI-lane batches only, through a separate
   unfrozen build (branch chore/reserve-share-midi from 3190b5597, one change: `--share reserve` selectable and capped
   at 100 USD). It is built outside the frozen program folder (the bin-root) and has its own sha256 manifest. Its outputs are labelled
   "unfrozen build <sha>, MIDI lane".

Rules for this file:
- No RC1 entry, stage, supplement block or offline entry uses the unfrozen build.
- MIDI-lane batches are not pooled into any RC1 estimate. RC1 spend is reported for each evidence line, apart from these batches.
- Paid work on the unfrozen build runs only after research's last evidence line has ended, unless a mock or dry run first
  shows that its spend records leave the frozen guard's totals and replay checks unchanged. The lock that allows only one paid stream at a time
  applies to it as well.
- No MIDI-lane count or cost is used in any estimate. The table below is an inventory only.

**What the production batches did** (build 3190b5597, key 2, claude-opus-5-5, effort high, output limit 8,192 tokens).
Counted again on 2026-12-12 from the result files and the song lists of each batch; equal to
`../research-review-audit/agents-1210b/b6-plan-token-failures.md` section 1. "Unknown" means that no planned number was found.

| Batch | Status | Intended | Attempted | Songs made | Plan cut off at the output limit | Plan refused |
|---|---|---|---|---|---|---|
| M0 | ended | unknown | 2 | 2 | 0 | 0 |
| M1, with M1c-1 to M1c-10 | ended | unknown | 30 | 23 | 7 | 0 |
| M2 | ended | unknown | 24 | 17 | 7 | 0 |
| M3 (arm F of protocol O) | ended | unknown | 40 | 29 | 9 | 2 |
| M4 | ended | unknown | 40 | 28 | 9 | 3 |
| Total | | | 136 | 99 | 32 | 5 |
| M5a (key 3) | not run: the dry run was refused because the cost could pass the cap; nothing was sent | unknown | 0 | 0 | 0 | 0 |

M0 to M4 cost 76.22 USD together. M5a's settings were used later for M6a and M6b, the row "plan16k" of Slot K in Section 7.3 of the technical report.

#### Committed disclosure lines for the MIDI lane (XC-23)

- **ML1** (register, "Spending outside", line 1; covers the MIDI lane against RC1 spend): "Research-share room left
  after the RC1 exploratory supplement was spent on MIDI-lane batches under the research share, labelled 'MIDI lane,
  owner reallocation, not evidence'. Those batches are not RC1 entries, not evidence and not pooled into any RC1
  estimate; RC1 spend figures are reported per evidence line, apart from them."
  - *Note, 2026-12-12.* **Not applicable as written: the reallocation did not happen.** No MIDI-lane line ran with
    `--share research`: all 381 hashed calls in the MIDI operator log name the engineering share, and T2 used the
    reserve share. Research's leftover room went to its own exploratory lines after RC1 (RR, P3 and RND; deviation
    items 45, 59, 60, 63 and 64). The last clause holds: RC1 spend is reported per evidence line, apart from the MIDI
    lane.
- **ML2** (register, "Spending outside", line 2; covers the MIDI lane and every RC1 line): "A separate unfrozen build
  (one change: the 100 USD reserve share selectable, capped at 100) was used for MIDI-lane spending only. No RC1
  entry, stage, supplement block or offline entry used it; every RC1 operator line records a binary hash that matches
  the frozen bin-root manifest cddd8b152."
  - *Note, 2026-12-12.* Two parts do not fit. (a) The build that T2 ran on, 8555d5e46, has seven commits over
    3190b5597 (the reserve share, role token and role turn settings, a session output bound), not one change. The lane
    also used two optimised builds: 65bcd68d7 for O, P5 and P2, and 0a05f7f21 for P1. (b) RP-031 stages 1 and 2 have
    no per-call hash (RP1 in rp031-report-v2.md). Hash lines exist for R-1 to R-6 and the offline entries, and all match.
    That no RC1 line used an unfrozen build holds (XC-07, XC-10).

---

## 7. Provider observations and earlier results (pointers)

These are not X or RC1 runs. None is a matched comparison, and none is a test of a claim.
- P1a (four "Lantern Hours" briefs; Qwen 3.8-27b before EP-25, Claude Opus 5.5 after it), MG-286 real arms, MG-375
  and MG-607: [technical-report.md](technical-report.md) section 6.11 (Table T10), [technical-report.md, merged baseline text](technical-report.md#merged-from-docslabpaperbaselinemd-rp-223-wave-2-2026-12-10) section
  4.3 and [../p1/RESULTS.md](../p1/RESULTS.md) on main.
- MG-286 offline benchmark and MG-287 validity study (prior negative results): technical-report.md section 6.9 and
  [technical-report.md, merged baseline text](technical-report.md#merged-from-docslabpaperbaselinemd-rp-223-wave-2-2026-12-10) section 4.2.

---

## 8. Count check

- X experiments: 8 (X1-X8). Rows in the inventory by experiment: 8. Rows of X8 numbers with a class: 20 rows; rows of the X8 flow: 9.
- RC1 registered entries: 42 (17 contrast, 13 check, 5 census, 4 by_construction, 3 reanalysis). Rows in 5.1, 5.2 and
  5.3: 42 each. This matches REG's index and REV-11's 42 sheets. The sha256 of the 42 entries in 5.1 is the same as in REG's index (all 42
  were compared at this merge).
- Entries to run: 40 (35 non-quiet, 5 quiet-window). Registered not_run: E43, E63 (whole entries); E32 part 2 (part).
- Paid evidence lines: 2 registered (RP-031 stage 1, supplement stage 2) and 1 exploratory supplement (6 ranked
  blocks). The MIDI lane is not evidence and is not counted.

---

## 9. Changes at the 2026-12-09 merge

Compared with the file of 2026-12-03 (X1-X7 only):
1. **Framing.** The word that the plan bans (plan section 2.1) is gone, also from sentences that deny it. The X1-X7 class is now
   "exploratory and descriptive; fixed in an internal plan before the run" (discrepancy item 4).
2. **Added:** denominator rules, verification classes (H, S, T for X1-X7; REV-04 classes for X8), registration
   chronology, per-experiment inventory, X8 with its denominator flow and marks for lost records, the 42 RC1 entries with
   outcome fields that were still empty, and the paid lines.
3. **The facts of that night:** offline order and start condition (5.4), E43 and E63 registered not_run under OD-R8-1 (5.5),
   the RC1 exploratory supplement (6.5, item 36) and the decision to use research money for the MIDI lane, which is not evidence (6.6, item 37).
4. **Fixes from the discrepancies file:** the text on the X4 velocity change now follows the code (item 1); X2 "5 of 23" and X5 "22 of 24,
   2,505 of 57,529" were added (item 2); so was a note on the line endings of `exp/briefs.json` (item 3).
5. **Order.** X4 is back between X3 and X5.
6. **Now only pointers:** the provider observations and the prior-protocol rows (section 7). The "Blocked arms" row
   is now a not-run list; the RQ18 text is updated.
7. **Deviation items** now cited: 1-18 and 22-37. Items 32-37 were appended on main (6deba9dcf); a branch without
   that merge shows only items 1-31 in its copy of deviations.md.

Not changed: every X1-X7 number, interval and p value stays as recorded. No number was recomputed for this file.

## Merged from docs/lab/p1/PLAN.md (RP-223 wave 1, 2026-12-10)

This section holds the full text of `docs/lab/p1/PLAN.md` as it stood before RP-223 wave 1; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### Pilot P1a: the current product's AI song flow on EP briefs (real Claude, then Qwen)

Owner approval 2026-12-03: "Approve $1.50". The Claude total cap is 63.741685 USD (62.241685 already counted by the harness, which charges a dispatch without a result at its worst case, + 1.50),
enforced by the existing harness's wire guard (`real_validation aisong --cap`): the worst case is computed before
each send, there is no resend, and the run stops at the cap. Research only: no product code, the key is passed as a
file path, and spend lines go to the shared `.autonomy/evidence/real-runs-20261201/spend.jsonl` (local file, not found on 2026-12-12) under target
`RESEARCH-P1/...`.

#### Why P1a first
The harness runs the product's current flow: MG-593 plan, then the coordinator with the MG-611 role tools. The lab
prompt kit is not wired in (EP-23), so P1a is the **baseline** that P1b (kit prompts, after engineering) will be
compared against. It measures what the product gives today on our briefs, against the same guards pilot P0 used.

#### Runs
| run | provider | brief | duration |
|---|---|---|---|
| C1 | Claude Opus (effort medium) | Ignition (below) | 200 s |
| C2 | Claude Opus (effort medium) | First Light (below) | 170 s |
| Q1-Q4 | Qwen 3.8-27b (LM Studio, once free) | all four EP briefs | as P0 |

Expected Claude cost is about 0.53 USD per run (MG-607). If C1 costs more than 0.95 USD, C2 is skipped.

#### Briefs (natural language, from docs/lab/ep-pilot/BIBLE.md S0)
- **Ignition:** "Driving, bright synth-pop instrumental in D major at 116 BPM, the energetic opener of an EP about a
  lighthouse night. Verses on I-V-vi-IV with a four-on-the-floor beat, choruses on I-V-bVI-bVII with a rock beat, a
  singable saw-lead hook that returns in every chorus, square arpeggio on top, warm pad and polysynth ostinato in
  the choruses, a bridge, about three minutes twenty."
- **First Light:** "Calm acoustic closing instrumental in G major at 84 BPM: piano verses on I-vi-IV-V with a flute
  melody, a broad anthem chorus with strings and a saw lead, brushed drums, ending on a bVI-bVII-I cadence, about two
  minutes fifty."

#### Measured per run (same guards as P0)
- Length in bars and seconds, compared with the brief.
- Hard gate and register collisions.
- Lead strong-beat chord tones (fit.py), and stepwise ratio and interval entropy over all lead tracks.
- Chorus hook recurrence.
- Requests, tool calls, proposals applied, cost and wall time.

Results go in `RESULTS.md`. MIDI and renders go to `out/p1-2026-12-03/` (local output, not kept; the results are in `docs/lab/p1/RESULTS.md`).

## Merged from docs/lab/paper/v2/reproduction-C.md (RP-223 wave 1, 2026-12-10)

This section holds the full text of `docs/lab/paper/v2/reproduction-C.md` as it stood before RP-223 wave 1; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### Reproduction Track C1: re-verification of the pre-freeze equivalence evidence (XR-08, research, 2026-12-09)

Label: "equivalence of the simplified experiment code on development inputs, before the freeze". This is a record
check. It is not a reproduction of any result.

Definition: [rev13-reproduction-plan.md](../research-review-audit/rev13-reproduction-plan.md) section 5, step C1.
Checklist row: [x06-research-closeout-checklist.md](../research-review-audit/x06-research-closeout-checklist.md)
XR-08. Pins: [reproduction-rules.md](v2/reproduction-rules.md), "Record pins".

Method. Nothing was built, run or tested. Committed files were read with `git show` and `git merge-base`. The six
gate logs and the manifest of MG-963/20261209T200610Z were read by direct path under `.autonomy/evidence/MG-963/`
and hashed with `sha256sum`. For comparison, the MG-963 run that the ledger records (20261209T185826Z) was hashed
in the same folder. No other evidence folder, no out/ folder and no holdout path was opened. The ledger was read
from origin/main (244efc807).

#### Part 1. Record check of the MG-769 freeze (summary)

Full table: [track-c1-record-check.md](../research-review-audit/track-c1-record-check.md) (c094637f9).

- Freeze record 3b30d4a9b: evidence-build.json (43dd397e...), freeze-env.json (0e65b221...) and qt-listing.txt
  (3aa654f4...) hash to their pins. The source commit is 3190b5597. All 102 predecessor records are pass and their
  revisions are ancestors of the freeze commit. **Pass.**
- Bin-root manifest cddd8b152: file hash f3557d99... equals its pin; 46 rows; the 8 tool rows equal the freeze
  record. **Pass.**
- Record pins in reproduction-rules.md: all equal. **Pass.**
- Post-freeze gate MG-769/20261209T213937Z on 06b90be17: the gate commit descends from the freeze and adds no build
  input. The ledger entry agrees with the freeze record. Its logs and the 2007/2007 and 921/921 counts are not in
  git, so they rest on the ledger alone. **Pass for the record chain; counts not verifiable from commits.**
- Commit chain freeze, record, gate commit, manifest, pass record: linear. **Pass.**

No hash mismatch was found in part 1.

#### Part 2. MG-963 equivalence evidence

##### 2.1 Gate MG-963/20261209T200610Z: hashes

The manifest names `source_revision` 3190b5597e03c27e7654af6060f7b9c455e4675c, `worktree_dirty` false, six steps,
all exit code 0.

| File | Recomputed sha256 | Recorded value | Result |
|---|---|---|---|
| manifest.json | fc1c979172f1b2e1e5aa1048c4ee36cb6381ec8d2afd0f2d1efc41dd4f9340e1 | fc1c9791... (baseline-readiness-note, plan section 5, XR-08) | Pass |
| configure.log | 5764e9fa0ce862a9f486d9c0df4c2d89be41d1f4622550b5332aac171fc83d68 | manifest | Pass |
| build-release.log | 843538712513c5aac5bc034cef39d4f3afc7df71804e1116722e55680b5c3178 | manifest | Pass |
| test-release.log | ee46abe241bca359f712a28a005ed73ed4600b36710ba0cd15664cd2896618a4 | manifest; ee46abe2... (baseline-readiness-note, plan) | Pass |
| core-configure.log | d9fc4a5fb295ae82712ab50d313fa45be9873123df9b6f2de23751af3b47f56d | manifest | Pass |
| core-build-release.log | 83497da569b02fdd69409d077a403f63bbd2cd62d9d6a39200499866f6232083 | manifest | Pass |
| core-test-release.log | a15ca3b9d0d9dcc6368e81b3e8b7429efd5f3e4d31cc74d27ace3dc57bdd43af | manifest; a15ca3b9... (baseline-readiness-note) | Pass |
| known-flaky.txt | e3b0c442... (empty file) | baseline-readiness-note: "known-flaky empty" | Pass |

Ledger citation. The MG-963 ledger entry on origin/main does not cite this run. It records pass on run
20261209T185826Z at d477a5040 (the previous candidate). The strings 20261209T200610Z, fc1c9791 and ee46abe2 do not
occur in the ledger. The 200610Z values are cited only in committed research docs (baseline-readiness-note,
rev13 plan, X06 checklist). For completeness, the six log hashes of the ledger's run 185826Z were recomputed: all six
equal the ledger's `log_sha256` values (configure eeabe0bf..., build-release 3cc0f34b..., test-release 3b22274d...,
core-configure e67dd474..., core-build-release 275c84f5..., core-test-release 9f007edc...). That run also shows
2007/2007, research.r7_runner_slim passed, and 67 r7_equiv lines passed.

Result: **pass**. Every hash equals its recorded value. Citation gap (not a custody finding): the gate on the freeze
commit is not in the ledger; the plan's wording "as cited in the ledger" does not hold for this run.

##### 2.2 Test verdicts in test-release.log (200610Z)

- Summary: "100% tests passed out of 2007". Four tests are skipped by design (mcp.export_musicxml_xsd,
  export.musicxml_xsd, governance.r6_corpus_census, governance.r6_critique_stored_corpus). Core:
  "100% tests passed out of 921", one skipped (mcp.export_musicxml_xsd).
- r7_equiv_* tests: 66 started, 66 passed, none failed, none started twice. They are 64 `research.r7_equiv_*` (42
  entry tests and 22 `_failing_verdict` tests) and 2 `evidence.r7_equiv_*` (compare, refuses_registered).
  `governance.r7_equivalence_report` also passed (0.12 s).
- research.r7_runner_slim (test #963): started once, "Passed 408.72 sec", at position 1849/2007, right after
  research.r7_equiv_e15 ended. No rerun line. known-flaky.txt is empty.
- The runner_slim flake. The post-experiments sweep (row 2) names a flake in gate GD, where the test passed only on
  the rerun. This log does not show it: one attempt, passed. The ledger's run 185826Z also passed it on one attempt
  (446.69 s). The E06/E29 serial comparison commit 88f7998ee (per-side timeout option) is an ancestor of 3190b5597.

Result: **pass**. Every r7_equiv_* test and research.r7_runner_slim passed on the freeze commit, on the first
attempt.

##### 2.3 Equivalence report against the log

Report: docs/lab/engineering/rounds/round7/equivalence-report.md. Status line "complete". Last change aa4893a8e
(2026-12-08 17:57 EST), before the freeze.

| Check | Result |
|---|---|
| sha256 at 3190b5597, at origin/main and at research HEAD | e3ad11fc31474b889a66ba9b4d0a3b735ef2f081b11bd626beff416fdbb3ad1a at all three. No committed record states a hash for the report, so this shows only that it is unchanged since the freeze |
| r7_equiv_* tests the report names | 59 distinct names. All 59 passed in the log. None named in the report is missing from the log |
| Tests in the log not named in the report | 7, all passed: evidence.r7_equiv_compare, evidence.r7_equiv_refuses_registered and the `_failing_verdict` tests of E13, E14, E15, E26, E60. Extra coverage, not a mismatch |
| Row verdicts | 42 entries: 29 `pass`, 13 `deviation`. A `deviation` row means "unproven" under condition 8, not a failing test, so it does not conflict with a passing test |
| Orchestration O9 (thin wrappers) | Report says pass, citing the MG-963 and MG-964 wrapper proof; orchestration.md names research.r7_runner_slim among O9's tests. The log shows it passed |
| governance.r7_equivalence_report | Passed in the log |

Result: **pass**. The report's verdicts agree with the log. The report itself was not re-run (C1 runs nothing).

##### 2.4 Deviation item 26

Text: docs/lab/paper/deviations.md item 26 (appended 643e27ab7, owner-approved 2026-12-08). Its line hashes to
c10ed8a3... at 3190b5597, at origin/main and at research HEAD, so it is unchanged since the freeze.

Open D items (13): D2 (E04), D3 (E07), D5 (E13), D7 (E15), D8 (E17), D10 (E32), D14 (E44), D16 (E49), D17 (E50),
D18 (E51), D20 (E56), D21 (E57), D22 (E58). Closed (14): D1, D4, D6, D9, D11, D12, D13, D15, D19, D23, D24, D25,
D26, D27.

| Check | Result |
|---|---|
| Open set equals the report's "Open items" | Pass. The report lists D1-D27; the 14 marked CLOSED and the 13 open ones match item 26 exactly |
| Open set equals the report's 13 `deviation` rows | Pass. Same 13 entries |
| Open set equals plan section 5 | Pass |
| D27 condition ("once the E06 log cites its planted not_run case") | Met. The report's E06 row and Open items say D27 closed in the log (research check 7528259ff) |
| Item 26 says "no log reports a field that differs" | Consistent. The gate shows every equivalence test passed. The open items are gaps in proof, which a passing test does not close |
| D7 asks for the tool-safety fuzz to be rechecked on the release build | Informational. The release log shows cli.r6_toolsafety_fuzz passed (0.33 s). The log does not show whether this is the recheck D7 means. D7 stays open |

Result: **pass**. Item 26 describes what the log and the report show.

#### Verdicts

| Item | Verdict |
|---|---|
| Freeze record (part 1) | Pass |
| Bin-root manifest (part 1) | Pass |
| Record pins (part 1) | Pass |
| Post-freeze gate MG-769/20261209T213937Z (part 1) | Pass for the record chain; logs and counts not verifiable from commits |
| Gate MG-963/20261209T200610Z hashes | Pass. All 8 files equal the manifest and the cited values |
| r7_equiv_* verdicts | Pass. 66 of 66 passed, first attempt |
| research.r7_runner_slim | Pass. One attempt, 408.72 s; the GD flake does not appear |
| Equivalence report against the log | Pass. 59 of 59 named tests passed; report unchanged since the freeze |
| Deviation item 26 | Pass. 13 open items match the report and the plan |

**Overall C1 verdict: pass.** A later reading (`research-review-audit/equivalence-empty-check.md`, 2026-12-23) found that the comparison tool also answers "identical" when both sides lack the files it reads, so for E06, E09, E10, E11, E26, E31 and E32 the old and new code may have agreed only because both failed alike, and for E56 and E58 it cannot be told. E31 stays a possible shared failure that is not checked again; the other eight are to be rerun after the tool is fixed. This changes no verdict above.  No hash differs, so there is no custody finding for the PM. Two gaps remain:

1. The MG-963 ledger entry records run 20261209T185826Z on d477a5040, not the gate on the freeze commit. The
   200610Z run and its hashes are cited only in research docs. Both runs were hashed and both are consistent.
2. No committed record states a hash for the equivalence report or for the 200610Z gate logs other than the manifest
   and the baseline-readiness note. The report hash above is the first one written down.

## Short forms and terms

This list was added on 2026-12-22 and extended on 2026-12-23. It explains words only. Section 5.3.2, section 7, the quoted disclosure lines with their dated notes and the merged parts keep their wording.

| Term | Meaning |
|---|---|
| REG, MAT | the experiment registration; the run-readiness table (both are linked under "Sources") |
| RQ and a number | a research question in `preregistration.json` |
| E and two digits | an entry of the registration |
| C and two digits; -R and a digit | a claim of the paper; one of its reasons |
| MG or RP and a number | an engineering feature; a research work item |
| REV and a number; XC and a number | an internal review; an item of the closeout checklist |
| LLM; MGL | large language model; the program's text language for song plans |
| arm | one of the settings a study compares |
| cell | one planned run: one brief in one arm |
| brief | the short request for a song |
| seed | the start number for random choices |
| post hoc | decided after the results were seen |
| per protocol | failed, uncertain and not-started cells are left out, together with their partner in the pair |
| p | how often a difference at least this large would appear by chance if there were no real difference |
| 95% interval | a range of values that fit the data; a wide range means little is known |
| Wilson, Newcombe | two methods to compute the interval of a share, and of a difference between shares |
| McNemar b and c | in paired yes/no results, the pairs in which only the one arm, or only the other arm, said yes |
| Wilcoxon test | a test on paired differences that uses their order of size |
| Holm | a correction for testing several differences at once |
| rho | rank correlation: 1 means two lists always rise together, 0 means no common direction, -1 means one falls when the other rises |
| MDE | minimum detectable effect: the smallest difference the design could find with good chance |
| byte-identical | two files are equal in every byte |
| CRLF, LF | the two ways to end a line in a text file, on Windows and on Linux |
| contrast (a weight) | a planned comparison with one test for its main measure |
| check (a weight) | pass or fail against a limit fixed before the run |
| census (a weight) | counts over a fixed set, with no interval and no p |
| by_construction (a weight) | the result follows from how the program or the input is built |
| reanalysis (a weight) | a new look at units that had been analysed before |
| primary, secondary | the one main measure of an entry, fixed before the run; its further measures |
| support, null, contrary | the result agrees with the claim or the check; no difference was shown; the result points against it |
| stratum, strata | a part of the data that is reported on its own |
| dv and a number | an item of `deviations.md`, like DEV |
| "rulings" and a § number | a decision of the research lead in `../research-review-audit/rulings-2026-12-10.md` |
| Slot and a letter | a block of results fixed before the runs; Slots C-L are kept in technical report Sections 7.3-7.11 |
| one-shot, plan-first | the model writes the whole song plan in one request; the program's own route, in which a plan is made and approved before the song |
| k | the number of plans made for one brief, from which one is chosen |
| effort | the setting that tells the model how much work to put into an answer |
| billed, booked | billed: the cost shown in the request logs; booked: also held against the spending limit, without such a bill |
| wire log, op.log, room.log | the log of the requests sent; the log of the offline runs; the log of a paid line |
| MIDI lane | engineering's paid runs that make songs; not evidence |
| X38 corpus | the recorded plans that were made again after the first ones were lost |
| bin-root | the folder with the frozen program files |
| mock | a stand-in for a provider or a model; it sends nothing |
| known-groups test | change the input so that the measure should fall, then see whether it falls |
| ceiling | both arms reach the highest possible score, so no difference can show |
| non-dominated (ND) | no other candidate is at least as good on every objective and better on one |
| composite | one score made from several metrics with weights |
| Kendall tau | agreement of two rankings: 1 is the same order, 0 is no common order, -1 is the opposite order |
| bootstrap, permutation | two ways to see how much a number can vary: draw the data again many times; shuffle the labels or the order many times |
| SMF | standard MIDI file |
| ICC; AUC | the share of the variation that lies between briefs; the area under a curve |
