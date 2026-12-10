# Draft: run and coverage inventory and methods audit (file 5, `paper/experiments.md`)

Research draft, 2026-12-09 (EST). File 5 of the 11 final research files in
[rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md) section 6.1. It is a draft. It does not replace
[../paper/experiments.md](../paper/experiments.md), which tests read and which stays unchanged until the lead merges
this text into it.

Scope: X1-X8 and every RC1 entry. For each: planned, attempted, completed, failed or not run, with denominators,
artifact paths and sha256 where committed, and the registration chronology.

Sources (read only):
- X1-X8: [../paper/experiments.md](../paper/experiments.md), [../paper/exp/x8-results.md](../paper/exp/x8-results.md)
  and `x8-results.json`, [../paper/exp/x8-plan.md](../paper/exp/x8-plan.md), manuscript sections 4.1-4.6, 5.1-5.9 and
  5.13, [../paper/artifact-manifest.json](../paper/artifact-manifest.json), [../paper/deviations.md](../paper/deviations.md),
  and [rev04-x8-disclosure.md](rev04-x8-disclosure.md) for which X8 numbers are verifiable.
- RC1: [../round7/run-readiness-matrix-2026-12-08.md](../round7/run-readiness-matrix-2026-12-08.md) (MAT),
  [../round6/experiments-r6.md](../round6/experiments-r6.md) (REG, the registration; never edited),
  [rev11-fill-sheets.md](rev11-fill-sheets.md) (deviation ids per entry),
  [../paper/v2/rp031-report.md](../paper/v2/rp031-report.md), [../paper/v2/rp031-protocol.md](../paper/v2/rp031-protocol.md)
  and [../paper/v2/paid-supplement-draft.md](../paper/v2/paid-supplement-draft.md).

What was not done:
- No run output was read. No folder under `out/` was opened, listed or searched. No holdout path and no private
  results repository was touched.
- No RC1 outcome is written or predicted. Every RC1 outcome field below is empty.
- Where this draft and a source differ, the source wins. REG wins over MAT.

Evidence labels follow the plan (section 2.1). Every X number below is **Observed** unless it is marked post hoc.
Every X1-X8 number is exploratory and descriptive. "Preregistered" means only "fixed in the internal plan before the run".

---

## 1. Denominator rules

These rules apply to every row in sections 3-5.

1. **Count each kind apart.** Run attempts, entries, arms, units (briefs, songs, prompts, cells, pools, cases), seeds,
   realisations, tracks, MIDI files and provider requests are separate counts. They are never summed across kinds.
2. **n counts distinct units.** A repeat of a deterministic run is a determinism check, reported apart. It never adds
   trials (REG conventions, "Units").
3. **Registered n is fixed by the entry text.** The effective n is the number of units with a scored primary value.
   Every row reports "effective n of registered n" and lists each cause of shrinkage: technical exclusions listed in
   `attempts.jsonl`, plan files excluded for a hash mismatch, units cut by a guard (the 3600 s per-call analysis TIMEOUT of E41 and E49, the paid
   `--timeout 600`), and pairs with a zero difference dropped by the Wilcoxon test.
4. **Exclusions are only the registered kinds.** Most entries exclude only pre-declared technical failures (crash with a
   recorded exit code, timeout), each counted and listed. No exclusion is ever based on a metric value.
5. **Not run and not estimable are statuses, not exclusions.** A part that did not run (X5 export roundtrip, E32
   part 2) is listed with its reason. It is not in any denominator. A contrast that ends not run or not estimable keeps
   its place in its Holm family and in the round-level m = 17, with p = 1, and is named (REG conventions).
6. **LLM data: intention to treat and per protocol.** Under ITT a failed, uncertain or not-started cell scores as a
   failure (0). Per protocol drops those cells, pairwise. Both are reported, side by side.
7. **Selection on acceptance is stated.** X8's 183 plans are the accepted cells of 229. A rate over 183 is conditioned
   on acceptance. It is not a feasibility rate. Any rate about the model route uses 229 cells.
8. **A new sample is never pooled with the record.** The X38 regenerated corpus is a new sample, not a restore
   (deviation items 23-25). Its arm denominators differ (the Claude tools arm covers seed 7 only, 25 prompts). It is
   reported beside the original, never merged.
9. **Census, check and by-construction entries report counts over the frozen set.** No interval and no p. The
   denominator is the size of the frozen set.
10. **Case-level and cluster-level counts go together.** Where cases share a song, brief or workspace, the
    cluster-level count is given beside the case-level count (lesson of X4, deviation item 15).
11. **Paid work.** The unit is the brief (n at most 30). A cell is brief x arm. The 5 engine seeds per plan are
    realisations averaged into the cell value, not units. Arm D's k = 10 plans are candidates, not units. The C2 and
    variance blocks are extra descriptive samples, outside the Holm family.
12. **Holdout.** An entry not run because the holdout stays sealed has no result of any kind. Nothing is inferred
    from it.

---

## 2. Verification classes

### 2.1 X8 (REV-04 classes, unchanged)

From [rev04-x8-disclosure.md](rev04-x8-disclosure.md) section 1. The raw MG-286 record was found missing on
2026-12-07 (deviation item 23).

| Class | Meaning | Re-verifiable now |
|---|---|---|
| C | In a committed machine-generated result file (`x8-results.json`, corpus census, error taxonomy) | Counts stand; inputs gone, but 187 input hashes are committed and would verify a restore |
| D | Arithmetic on class C numbers | Yes |
| G | From committed code or git history | Yes |
| P | Parser-only proxy; needs only committed prompts and the pinned binary | Yes, if the pinned `midigenesis.exe` (d5590d71...f67b7) is kept; not re-run |
| R | Read from the raw record only, written into prose | **No. Lost record.** |

### 2.2 X1-X7 (extension for this draft; not a REV-04 class)

REV-04 covers X8 only. No loss is recorded for the X1-X7 outputs. This draft did not check that they are still on
disk, because `out/` was not opened.

| Class | Meaning | Re-verifiable now |
|---|---|---|
| H | From a gitignored result file under `out/paper-exp/run1/` whose sha256 is committed in `artifact-manifest.json`; briefs, fixtures and scripts are committed | Yes, by hash, if the file is present; and by re-run on the pinned binary |
| S | Post hoc, from a committed `exp/posthoc_*.py` script over the saved outputs; its output (`out/paper-exp/run1/posthoc/`) is not hashed in the manifest | Re-runnable only; no committed hash |
| T | Stated in text only; no committed log | No |

---

## 3. X1-X8: run and coverage inventory

### 3.1 Common setup (X1-X7)

| Field | Value | Class |
|---|---|---|
| Source pin | f30c9b8df05c47f5569f60d12fd0d29c05294b0a; source diff against the pin empty (deviation item 4) | G |
| Binaries | `midigenesis.exe` d5590d71cc7a0a892859617780ce7884d2b655ed5f3c4d27b0dcfc7dbe5f67b7; `midigenesis_ws.exe` 69333a7542cf4e28f24ae5fbb7b989f1f5e6beee280eb569f89e361be0e83371; Release, MSVC (version not recorded, item 18; recovered post hoc as 19.51.36260.0), Qt 6.11.1, Windows 11 x64 | H (manifest) |
| Network, provider, spend | None in any X experiment | G (scripts have no provider path) |
| Briefs | 24, `exp/briefs.json`, generator `exp/briefs.py`, seed 20261203, frozen before the first run | H |
| Fixtures | 20 MGL fixtures (4 EP pilot, 16 song trials), each hashed in the manifest | H |
| Logged commands | 1,096 (336 for X1/X2, 144 for X3, 616 for X5-X7), all exit 0, 26.8 s logged wall time | H |
| Unlogged commands | 360 second `analyze` runs in X5-X7, return code unchecked; all X6/X7 values come from them (item 9) | T |
| X4 requests | 2,387 logged workspace requests, 132 s | H |

Note on line endings (checked 2026-12-09, see [experiments-discrepancies.md](experiments-discrepancies.md) item 3): the
committed blob of `exp/briefs.json` hashes to the manifest value 3b1a61af... (`git show HEAD:docs/lab/paper/exp/briefs.json
| sha256sum`). `.gitattributes` line "docs/lab/paper/exp/briefs.json text eol=lf" (commit f6e5d9cb1, 2026-12-05) makes
every fresh checkout LF. Only a working copy written before that rule and never re-checked-out is CRLF; it hashes to
6e44663c.... `exp/x12_analyze.py` is in the same state (blob 909c6c01..., the manifest value). A re-check hashes the
committed blob or a fresh checkout.

### 3.2 Registration chronology

| Block | Plan | Committed | First run | Exposure before the run | Post hoc work |
|---|---|---|---|---|---|
| X1-X7 | `preregistration.json` (internal, same team, no registry) | 8e671c2c, 2026-12-03 04:36 UTC | about 11 minutes later | None recorded. X4 fault types were not in the plan; the X4 harness was committed after the X4 run (item 8) | Items 10-16 (after the adversarial review) |
| X8 | `exp/x8-plan.md` | 0f939fec, 2026-12-03 18:53 EST | 2026-12-03 23:54:48 UTC | One plan compiled once to learn the hash convention; keyword frequencies listed (item 22) | `x8_analyze.py` written after the run and committed with the results (826ebb78, about 3.5 min after the last command); post hoc items listed in `x8-results.md` |

### 3.3 Per-experiment inventory

| Exp. | Planned units | Attempted | Completed | Failed | Not run (planned part) | Denominator used | Class |
|---|---|---|---|---|---|---|---|
| X1 | 24 briefs x 3 seeds (`generate`, repeated); 20 fixtures x 3 seeds (`mgl compile`, repeated) | 72 + 60 pairs | 72 + 60 | 0 | None. Environment perturbation was not planned | Pairs (enumerated) | H |
| X2 | 24 briefs x 2 arms (prose, structured) x 3 seeds | all | all | 0 | None. Genre was not scored (post hoc only); duration not scored in the structured arm (as planned) | Briefs (n = 24) | H; genre S |
| X3 | `density`: 6 strategies; `energy`: 6 strategies (exploratory, item 2); levels as planned | all (144 logged commands) | all | 0 | Level 4 of `density` never sampled (truncation, item 13) | Strategies (6 per parameter) | H; levels 1-4 S |
| X4 | 8 workspaces x 4 classes x 10 cases | 320 cases; 41 lock-setup steps | 320; 41 of 41 | 0 | Concurrent writers, crash recovery, GUI and MCP paths (not planned) | Cases (320) and workspaces (8) | H; fault-type design T (item 8) |
| X5 | 20 fixtures + 24 generated projects, compile, decompile, compile | 44 | 44 | 0 | MIDI export and re-import roundtrip; tempo and metre map comparisons | Roundtrips (44) | H; loss cause S |
| X6 | 24 prose-arm pieces (seed 1) x 4 perturbations; 8 named metrics | all | 7 of 8 metrics | 0 | `interval.gap_fill` not reported by the CLI (39 of 110 metrics reported, item 5) | Pieces (24) per metric | H (values from unlogged runs, item 9) |
| X7 | 24 briefs x 10 seeds = 240 candidates; 5 objectives; 200 random weightings per brief | 240 | 240 | 0 | None | Briefs (24) | H (values from unlogged runs, item 9); null S |
| X8 | 229 recorded cells (all accepted plans replayed); measures 1-6 of `x8-plan.md` | 183 plans; 1,036 commands; 187 inputs hashed | 183; 0 non-zero exits | 0 commands failed | Measure 5 for recorded arms A0-A3 and A4, and genre for LLM arms: `not_estimable` | See table 3.5 | C, D, G, P, R (table 3.4) |

### 3.4 Numbers by experiment, with class

**X1 Determinism**
- `generate` repeated: 72 of 72 byte-identical (Wilson 0.95-1.00). H.
- `mgl compile` repeated: 60 of 60 identical (0.94-1.00). H.
- Canonical note events identical in every pair; 3 distinct outputs per brief for seeds 1-3. H.

**X2 Prose vs structured**
- Tempo, key, metre at seed 1: 24 of 24 per arm. Duration (prose, all seeds): 72 of 72. H.
- Paired difference 0 for every brief (ceiling, item 6). H.
- Post hoc: requested genre preset in 6 of 24 (prose) vs 24 of 24 (structured); McNemar b = 18, c = 0, p = 7.6e-6;
  Newcombe paired 95% 0.51-0.88 (item 12). S.
- Post hoc: 5 of the 23 non-default genre names recognised. One of the 6 hits is B12, which asked for the default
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
- Edit operation: control, stale and locked cases change one note's velocity by a delta drawn per case from the
  non-zero integers in -20..+20 that keep the velocity in 1-127 (`exp/x4_run.py` lines 123-129, `velocity_edit`;
  called at lines 204, 218, 256). Invalid cases make no velocity change; each injects one of the 10 field or id faults
  (lines 132-165, `apply_invalid`, called at line 233). The harness docstring (lines 10-11) says "the same operation"
  for all classes; the code shows that holds for three classes only. G.
- `x4_results.json` 30bc39ee...1a27cb; `attempts_x4.jsonl` f92e4a08...aa91d; `x4_cases.jsonl` 3e2406e5...7fdc (manifest).

**X5 Roundtrip**
- Fixtures 19 of 20 identical; generated 2 of 24; overall 21 of 44 (Wilson 0.34-0.62). H.
- Post hoc: 2,521 events lost, 0 added, all same-pitch overlaps; warnings sum to 2,521 (item 14). S.
- Generated projects with overlaps: 22 of 24; 2,505 of 57,529 canonical note events (4.4%), 24 to 302 per affected
  piece. 57,529 is the total of all 24 generated projects (the 22 affected hold 56,403). Source: the fact audit's
  recomputation from `x567_results.json` X5 rows (hashed in the manifest), recorded in
  `paper/archive/review-wave2/fact-audit-C.json` line 489 and `fact-audit-D.json` lines 461-464. Check: 2,521 total
  lost minus 16 in the fixture `02_long_watch` (`experiments.md` line 94) = 2,505. H.

**X6 Metric behaviour**
- 5 of 5 testable pitch metrics passed known groups; 2 misassigned (interval entropy, accent alignment); 1 missing. H.
- Accent alignment under velocity scaling: 11 of 24 within 0.05 (13 of 24 moved more). H.

**X7 Pareto vs composite**
- Non-dominated per brief: median 8 of 10 (range 5-10). H.
- ND fraction outside the composite top 3: mean 0.68 (cluster bootstrap 0.64-0.71). H.
- Median Kendall tau 0.42 against 200 random weightings. H.
- Post hoc null: 0.70 expected; permutation 95% 0.663-0.737; P = 0.15; floor 0.59 (item 16). S.

**X8 Recorded LLM plans on the pinned build** (row numbers from REV-04 section 2)

| Number | Class |
|---|---|
| 229 recorded cells; 56 / 55 / 59 / 59 by arm | C |
| 183 accepted; 54 / 55 / 46 / 28 | C |
| 46 failed (2 Claude, 44 Qwen); 37 without diagnostics, 9 with (4 syntax, 3 unknown names, 2 other) | C, D |
| The 37 "on the output budget or the tool protocol" (reason words) | R, lost record |
| 48 / 77 / 58 accepted after 0 / 1 / 2 repair turns; arm split 0/12/42, 14/41/0, 6/24/16, 28/0/0 | R, lost record |
| Tool-call counts (all 28 Qwen-tools plans; 6 of 14 Claude-tools zero-repair plans) | R, lost record |
| 125 of 183 accepted within one repair turn | R (derived from R), lost record |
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

### 3.5 X8 denominator flow

From REV-04 section 3. The repair-turn split is from the lost record and cannot be re-checked.

| Step | Count | By arm (Claude direct / Claude tools / Qwen direct / Qwen tools) | Class |
|---|---|---|---|
| Recorded cells | 229 | 56 / 55 / 59 / 59 | C |
| Failed, no plan | 46 | 2 / 0 / 13 / 31 | C, D |
| of which without diagnostics | 37 | not split by arm in a committed file | C |
| of which with diagnostics | 9 (4 syntax, 3 names, 2 other) | 2 Claude, 7 Qwen | C |
| Accepted | 183 | 54 / 55 / 46 / 28 | C |
| of which 0 / 1 / 2 repair turns | 48 / 77 / 58 | 0/12/42, 14/41/0, 6/24/16, 28/0/0 | R, lost record |
| Replayed on the pinned build | 183 | 54 / 55 / 46 / 28 | C |
| Scored in measure 5 (seeds 2026 and 7) | 176 | 54 / 55 / 42 / 25 | C |
| Seed 99, measures 1-4 and 6 only | 7 | 0 / 0 / 4 / 3 | C |

Checks: 56 + 55 + 59 + 59 = 229; 229 - 183 = 46; 37 + 9 = 46; 176 + 7 = 183. The 48 + 77 + 58 = 183 check only shows
the lost figures are consistent with each other.

### 3.6 Methods audit, X1-X8 (from the deviations file; nothing new)

| Exp. | Issue | Item |
|---|---|---|
| All | Internal registration, same team, no registry; compiler version not recorded | 8, 18 |
| X1 | One machine, one build, no perturbation | design (manuscript 5.9) |
| X2 | Ceiling by design; genre unscored and fell back to the default for 18 briefs | 6, 12 |
| X2 | Newcombe intervals promised, computed only post hoc | 11 |
| X3 | Levels truncated to integers; level 4 not sampled; rho ignores magnitude | 13 |
| X4 | Harness committed after the run; fixed class order (no false refusals under locks measured); interval unit | 7, 8, 15 |
| X5 | Export roundtrip not run; run log cut the warnings; first explanation of losses wrong | 14 |
| X6 | Gap fill not measurable; two metrics misassigned; values from unlogged runs; no identity re-serialisation control | 5, 9, 10 |
| X7 | Endpoint indistinguishable from a random ranking; composite weights never varied; values from unlogged runs | 9, 16 |
| X8 | Pre-plan look; analysis script after the run; post hoc measures; raw record lost | 22, 23 |

---

## 4. RC1: the 42 registered entries

All 42 are offline (cost class `offline`). Every entry depends on MG-666, MG-662, MG-721 and MG-769. Build: the
evidence build at freeze commit 3190b5597e03c27e7654af6060f7b9c455e4675c, release-folder manifest cddd8b152 (46 files),
as pinned in `rp031-report.md` section 2. Seeds: the 20261203 family in the manifest (E56-E58 also the recorded seeds
of `cells.jsonl`). Raw output path pattern: `out/experiments/E-NN/<run-id>/` with `MANIFEST.sha256`, `attempts.jsonl`,
journals and an `index.csv` per song set (MAT; names only, not opened).

Weights: 17 contrast, 13 check, 5 census, 4 by_construction, 3 reanalysis. Only the 17 contrasts have a Holm family.
Family C13-R1 has two members (E43, E59). Round-level m = 17.

### 4.1 Registered identity and disclosures

Deviation items: DEV n = `paper/deviations.md` item n; V2:n = `v2/deviation-log.md` row at line n (as cited in
REV-11). "Pre-run declaration" is a fact fixed before the run, not an outcome.

| Entry | Run id | Weight | Family | Entry sha256 (REG index) | Deviation items | Pre-run declaration or run condition (MAT) |
|---|---|---|---|---|---|---|
| E01 | MG-772 | check | - | 206e81e7d4cad3c4402fff8c6dfc4d6e92a607a6c1cac594f8ce65ee77ceedba | V2:48 | Needs core-release and fp-fast-probe configurations; FZ-06 per call |
| E02 | MG-783 | contrast | C02-R1 | 92c294e4a4a315a945af0263a934d880081d0be526d8a8aaef236d8f3061bb28 | DEV 23; V2:34, 58 | Floor condition (FZ-15); recorded-plan strata read the X38 corpus |
| E03 | MG-784 | contrast | C16-R1 | af5c7f5c92d806ceb0d8f7f033147dfd9f18c5c483f91d9f88ad538deec1a14b | V2:38; DEV 2, 13 (background) | ENERGY condition (FZ-15) |
| E04 | MG-770 | contrast | C15-R2 | 3fb19d7d05c2368910b839c700b7c6219e3db636d5f58e5d13735352bae992bf | DEV 23, 26 (D2), 28; V2:12, 28, 55 | One registered positive checked by a product test (DEV 28) |
| E05 | MG-771 | contrast | C05-R2 | 3f5b21d23a2753400a729cef5b13a080b3b16cfa0539f7111d9c97166df6a635 | none entry-specific | Harness fix e8e9bd6cf in the gate (FZ-14) |
| E06 | MG-775 | contrast | C07-R3 | 9b8c123b92e36b4a12467b3ec386331d75d9d3d803c5b22bcdc99189f4eee6dd | none entry-specific | runner_slim blocker lifted (88f7998ee) |
| E07 | MG-774 | check | - | 79f8a9bcdb244cf50994b76673fa46ff25a92b0ec714c857e210e5d329d54c2c | DEV 14 (background), 23, 26 (D3) | None beyond MG-769 |
| E08 | MG-773 | contrast | C09-R1 | 814c6f180149bd2c8a03ac08ab9554a6b046739c16edf0fb2b44075173520fa5 | none | None beyond MG-769 |
| E09 | MG-780 | check | - | d570c5044c8182fb4dee4d935a769d1d780f9537d475fa36eda2a5743a07aa82 | none | None beyond MG-769 |
| E10 | MG-781 | contrast | C13-R3 | 9baaa7dc11fe9128dccc7cab460d31f33987b1b8b1e8f2d56f7e0b8b6e7169c0 | none | None beyond MG-769 |
| E11 | MG-782 | census | - | ca4a2b6a352d64786d34e374a5a828f469bc14db79b690309072245927b86fb1 | V2:50 | Pool condition (FZ-15) |
| E13 | MG-778 | census | - | bf89e44d966dcafaa32fd6660456628da0fd5e62c173f64f791d7c962201a429 | DEV 23, 25, 26 (D5); V2:58 | Reads the X38 corpus (new sample); corpus census known before the analysis |
| E14 | MG-777 | check | - | 9ad7d14224284cc3c17d9e2eb6251ba1e38dd8ecafd96193ecb145697ee3f7f8 | V2:22 | Mock provider only; zero transport |
| E15 | MG-779 | check | - | 0826680d652a8129d1eb414de362ee265be6210cb0644a491280d7d746e8feb2 | DEV 26 (D7); V2:20, 21, 49 | FZ-08 stack-overflow recheck; held only if unresolved |
| E17 | MG-785 | contrast | C17-R3 | 56d70b3f8b4687b705cd7b378c022fe98610fafa09795a990c6000eee2326795 | DEV 26 (D8); V2:16, 17, 24, 25, 27, 30, 31, 32, 37, 41, 46 | Transition variants exploratory |
| E26 | MG-825 | check | - | 9e9e56eb0d65f73c322eda77ef2df08c8e96ea84e948507c00f06af0b8b68ea3 | none | Runs last, after every bundle and E39 |
| E29 | MG-787 | contrast | C06-R1 | 3a60bc9f0ae8c756741c2d6dc92eb3fe2f0980c4d759dfbdcbbeea6c19980893 | DEV 23; V2:23, 26, 52 | Tied-pairs rule (FZ-15); runner_slim blocker lifted |
| E31 | MG-788 | contrast | C18-R2 | ceabaae62953378e1e32555bdf5544555000259620484253369319365bf52d03 | DEV 17 (background), 30; V2:28 | MAT records the primary as not estimable (no `album links`) and B-C degenerate by construction |
| E32 | MG-792 | contrast | C18-R4 | f6124d8e94f0c3a6060eba1d1850085d1fdfbb2033e629604cbca6957b239119 | DEV 26 (D10), 27, 29, 30; V2:28, 54 | Part 1 only; **part 2 declared not run** (DEV 29) |
| E34 | MG-793 | by_construction | - | 3d5fa4a964e726a65af9a1acce13aec310aa400ee0fb2c4e73320592e95636af | none | Scripted mock model; zero transport |
| E35 | MG-794 | by_construction | - | 225a94499683dca92aae9d8d1c2e09d3b096a2212c4a0496570b903d09aa6d54 | V2:35 | None beyond MG-769 |
| E36 | MG-797 | by_construction | - | bc36c00feb614cf4114cff28d21cc1b3f01e3a9fcd77b88b7b60cacfc9a61e8a | none | None beyond MG-769 |
| E39 | MG-822 | census | - | f0dd08789f28f9350955dab5a405007ccb6503eadbed53e0bbffad6fbb1b38be | V2:45, 54 | After its listed primaries; frozen M-2: 8 of 17 primaries representable (FZ-12); no new CLI run |
| E41 | MG-798 | check | - | 76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8 | none | Quiet window; 3600 s per-call analysis TIMEOUT, a timed-out call is an exclusion |
| E42 | MG-799 | check | - | 0d8db23f325031ccc532440779596767c807b8d7b30eee97828a2a0933acf883 | DEV 6, 12 (background) | Step list calls `--step set` only (FZ-07) |
| E43 | MG-800 | contrast | C13-R1 | d6e6958e9c4b0340c00969a105bfa196ef1aa85649ab03a8ef1b147c917307a5 | V2:42 | **Holdout entry; not run, holdout sealed (owner OD-R8-1)** |
| E44 | MG-801 | census | - | e89739eec0c29c8833523dfaabb0cd588923fda22d122ae59562558c3571091e | DEV 23, 26 (D14); V2:43, 44, 47 | 480 rows, 4 engine families named before any output (FZ-15) |
| E46 | MG-802 | census | - | 4d83efef7191cf173b5f47f859ebd60df4c38e339799936569cbe622f86c013b | none | Timing entry; quiet window; process snapshot at start and end |
| E47 | MG-803 | contrast | C04-R3 | d7283f3534b4b0d0fcb8fb331be942f662257df15e81d0d590ad8fc5b21f98c6 | DEV 31 | Two registered pairs scored by a product test, logs unread (DEV 31) |
| E48 | MG-804 | check | - | e418ede11842bc714625fd99802838059ef0d8699dc885362f242f7e4130bd8c | DEV 23 | Stored critiques; n frozen at registration |
| E49 | MG-805 | check | - | 04b59980f10feeab4d35992469942364c5c1879104d74e6b49e56436ec54348d | DEV 26 (D16) | Quiet window; SEED0 20261203, no SEED_SHIFT; 3600 s per-call analysis TIMEOUT, a timed-out call is an exclusion |
| E50 | MG-806 | contrast | C05-R3 | ebefe73b7709a2573f7a56e48994086de963e4a819e0f117957398ff5b628d35 | DEV 26 (D17) | None beyond MG-769 |
| E51 | MG-808 | check | - | 231178cfb98354ca4ef53f1d87a3940b5c63500fe7e79ac2657d17b044a36cc1 | DEV 26 (D18); V2:15, 18, 19, 29 | Reference limits; disclosed disagreement stays (FZ-15) |
| E52 | MG-809 | contrast | C01-R4 | 2d4cbe11db220c1c5cee10e9f00ad66f2f063bc549bc3237ca20c8dcea969e06 | V2:13, 14, 15, 33 | Excluded as an arm; reference limits (FZ-15) |
| E56 | MG-811 | reanalysis | - | b15a0d986f2479b4681a268d8272d3c0137b8934ad95110760df81fd4fd54680 | DEV 22, 23, 25, 26 (D20); V2:58 | Reads the X38 corpus (new sample); recorded seeds must match `cells.jsonl` |
| E57 | MG-812 | reanalysis | - | c75912caa8b034fe5da8d568b44cd2d93767028ceb5bef944867209751f74a0d | DEV 22, 23, 25, 26 (D21); V2:36, 58 | As E56 |
| E58 | MG-813 | reanalysis | - | 7e8132c4719d63fd41ad1f0639f4954f2f63ec2811d5e5ebe0258d8682aa5259 | DEV 22, 23, 25, 26 (D22); V2:58 | As E56; n is the accepted plans of the regenerated corpus, not X8's 183 |
| E59 | MG-815 | contrast | C13-R1 | f6f839ce2afdd5ba7ab4709a3afddda5f4966452e6fcfd29c6bc2bebf2d6de40 | DEV 23; V2:39, 51 | Controls condition (FZ-15) |
| E60 | MG-816 | by_construction | - | 3d9fbb96770576e838b1fc485990d355a0d1f3389dd299a727f272ad8866d15f | DEV 15 (background) | by_construction refusal property |
| E63 | MG-817 | contrast | C01-R3 | 85ea91ddefbab8fcf81196705743220b8a7e09a78036ec8bf4a79922ba54f0d9 | none entry-specific | **Holdout entry; not run, holdout sealed (owner OD-R8-1)** |
| E64 | MG-818 | check | - | a357893fba1419b38e7794d5d982624a73a8d5eb8768f68361f22fc0e38ae926 | V2:40 | Fixed pre-cell rule (FZ-15) |
| E65 | MG-819 | check | - | 8ff4caa5e4fb9b31d2ed21990d5d4f897aa9bfdc9c256c40cf9e8b131d5d6351 | none | None beyond MG-769 |

### 4.2 Registered denominators

Exclusion codes: **T** = only pre-declared technical failures (crash with exit code, timeout), each listed in
`attempts.jsonl`; **H** = plan files whose sha256 differs from their cell are excluded and listed, failed cells are
never excluded (ITT scores them as failures); **H2** = as H, but failed cells are outside the entry (E57 scores them);
**S** = a source entry with missing or mismatched raw data is `not_run` in E39 and listed; **K** = as T, and a sealed
file with a differing hash makes that source not estimable. Configuration is `release` for every arm unless stated.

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

### 4.3 Outcome fields (empty until filled from verified result files)

Fill only after the three checks of REV-11 section 1.3 pass (hash index, custody, provenance). Status is one of:
ran, not run (reason code), not estimable (reason), excluded by timeout guard. E43 and E63 are pre-declared not run;
their row is filled with that status and reason when the inventory is closed, and nothing else.

| Entry | Status | Attempts | Completed units | Valid | Failed | Technical excl. | Not run / not estimable parts | Effective n of registered n | Outcome category | Raw p (contrasts) | Holm-adj. p | Run path | MANIFEST sha256 | result.json sha256 | Run date (EST) | Active agents |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| E01 | | | | | | | | | | - | - | | | | | |
| E02 | | | | | | | | | | | | | | | | |
| E03 | | | | | | | | | | | | | | | | |
| E04 | | | | | | | | | | | | | | | | |
| E05 | | | | | | | | | | | | | | | | |
| E06 | | | | | | | | | | | | | | | | |
| E07 | | | | | | | | | | - | - | | | | | |
| E08 | | | | | | | | | | | | | | | | |
| E09 | | | | | | | | | | - | - | | | | | |
| E10 | | | | | | | | | | | | | | | | |
| E11 | | | | | | | | | | - | - | | | | | |
| E13 | | | | | | | | | | - | - | | | | | |
| E14 | | | | | | | | | | - | - | | | | | |
| E15 | | | | | | | | | | - | - | | | | | |
| E17 | | | | | | | | | | | | | | | | |
| E26 | | | | | | | | | | - | - | | | | | |
| E29 | | | | | | | | | | | | | | | | |
| E31 | | | | | | | | | | | | | | | | |
| E32 | | | | | | | | | | | | | | | | |
| E34 | | | | | | | | | | - | - | | | | | |
| E35 | | | | | | | | | | - | - | | | | | |
| E36 | | | | | | | | | | - | - | | | | | |
| E39 | | | | | | | | | | - | - | | | | | |
| E41 | | | | | | | | | | - | - | | | | | |
| E42 | | | | | | | | | | - | - | | | | | |
| E43 | | | | | | | | | | | | | | | | |
| E44 | | | | | | | | | | - | - | | | | | |
| E46 | | | | | | | | | | - | - | | | | | |
| E47 | | | | | | | | | | | | | | | | |
| E48 | | | | | | | | | | - | - | | | | | |
| E49 | | | | | | | | | | - | - | | | | | |
| E50 | | | | | | | | | | | | | | | | |
| E51 | | | | | | | | | | - | - | | | | | |
| E52 | | | | | | | | | | | | | | | | |
| E56 | | | | | | | | | | - | - | | | | | |
| E57 | | | | | | | | | | - | - | | | | | |
| E58 | | | | | | | | | | - | - | | | | | |
| E59 | | | | | | | | | | | | | | | | |
| E60 | | | | | | | | | | - | - | | | | | |
| E63 | | | | | | | | | | | | | | | | |
| E64 | | | | | | | | | | - | - | | | | | |
| E65 | | | | | | | | | | - | - | | | | | |

A dash means the field does not apply (no inferential p by registration). It is not a result.

Totals row (filled later): entries planned 42; attempted ___; ran ___; not run ___ (of which pre-declared 2: E43,
E63); not estimable ___; excluded by timeout guard ___; parts not run ___ (pre-declared: E32 part 2).

---

## 5. RC1 paid work (not registered Round 6 entries)

Neither line is one of the 42 entries. Both are exploratory by the owner's ruling of 2026-12-09. Neither moves a claim
or joins the 17-primary family. Pins from `rp031-report.md` section 2.

### 5.1 Registered fields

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
| Deviation items | DEV 32, 33, 34, 35; rulings R0-R7 (`rp031-report.md` section 8) | Same |
| Custody | Raw outputs in the private results repository; this repository keeps run ids, paths and sha256 only | Same |

### 5.2 Planned cells (from the registered texts and rulings)

| Arm | Stage 1 planned | Stage 2 planned (n = 30) | Unit of the cell |
|---|---|---|---|
| A | 6 | 30 (stage 1 replayed into the N = 30 folders) | brief |
| B | 6 | 30 (as A) | brief |
| C | 6 (P001-P006) | 24 new (P007-P030); 30 with stage 1 | brief |
| D | 6 briefs x 10 plans | 30 briefs x 10 plans | brief (one selected plan) |
| C2 | - | 30 | brief, descriptive |
| var-A | - | 90 (30 briefs x 3) | brief, descriptive |
| R | 6 | 30 | brief, context, 0 USD |

### 5.3 Outcome fields (empty)

| Line | Status | Briefs complete of planned | Cells ok | Failed (ITT) | Uncertain, not resent | Not started (room or cap) | Refused before dispatch | Requests sent | Charged USD | C2 provenance | Effective n | Run ids | result.json sha256 | index.csv sha256 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| RP-031 stage 1 | | of 6 | | | | | | | | | | | | |
| Supplement stage 2 | | of 30 | | | | | | | | | | | | |

Per-arm cells, costs, validity and adherence go in `rp031-report.md` tables T1-T7. Qwen stratum: not part of this
release (ruling 50ee0f937); not a failure and not an exclusion.

### 5.4 Related run outside RC1

The X38 regeneration (deviation items 23-25) reran the 30 tuning prompts before the freeze, on builds 6d4cc7969 and
17c4a82bd. It is not an RC1 entry. It is the input of E13, E56, E57, E58 and the recorded-plan strata of E02, E04, E07,
E29, E44 and E59. It is a new sample, not the record (REV-04 section 5). Its counts are not given here.

---

## 6. Count check

- X experiments: 8 (X1-X8). Per-experiment inventory rows: 8. X8 numbers classed: 20 rows; X8 flow rows: 9.
- RC1 registered entries: 42 (17 contrast, 13 check, 5 census, 4 by_construction, 3 reanalysis). Rows in 4.1, 4.2 and
  4.3: 42 each. This matches REG's index and REV-11's 42 sheets.
- Paid lines: 2 (RP-031 stage 1, supplement stage 2).
- Pre-declared not run: E43, E63 (whole entries); E32 part 2 (part).

---

## 7. What changes from the current `paper/experiments.md`

The current file covers X1-X7 only, from 2026-12-03. Proposed changes when this draft is merged:

1. **Framing.** The evidence-class table (`experiments.md` line 15) calls X1-X7 "Confirmatory (this paper,
   preregistered, offline)". The plan bans the word in the whole internal paper
   ([rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md) line 73, section 2.1). The word also appears at
   lines 17 and 185, in negated form ("never confirmatory", "not confirmatory"). New wording: "exploratory and
   descriptive; fixed in an internal plan before the run". Exact replacements in
   [experiments-discrepancies.md](experiments-discrepancies.md) item 4.
2. **X8 added.** X8 is absent from the current file (it lives in `exp/x8-results.md` and manuscript 5.8). This draft
   adds it with the REV-04 classes, the denominator flow and the lost-record marks.
3. **Verification class on every number.** New. X1-X7 numbers get the H, S or T class of section 2.2.
4. **RC1 inventory added.** The 42 entries and the two paid lines, with registered fields and empty outcome fields.
5. **Denominator rules and registration chronology added.** The chronology and the artifact paths and sha256 come from
   `preregistration.json` and `artifact-manifest.json` (plan section 6.2 merges both into file 5).
6. **Order.** X4 now sits after X7. It moves back to its place (X1-X8 in order).
7. **Kept as pointers only.** The provider observations (current section 4: P1a, MG-286, MG-375, MG-607) and the
   prior-protocol rows (MG-286, MG-287) are not X or RC1 runs. They move to the technical report, with a one-line
   pointer here.
8. **Blocked arms.** The "Blocked arms" row becomes a not-run list. The RQ18 text is out of date (the album layer
   exists; RC1 E31 and E32 test it).
9. **Details to carry over from the manuscript.** Three facts are in the manuscript but not in the current file: X2
   "5 of 23 non-default genre names"; X5 "22 of 24 generated projects, 2,505 of 57,529 events"; X4 "velocity changed
   by a random non-zero amount from -20 to +20 per case" (manuscript line 500). The current file (line 157) says
   "Every edit in every class is the same velocity change", which is wrong twice. The delta is drawn per case
   (`exp/x4_run.py` lines 123-129), and the invalid class makes no velocity change at all (lines 132-165, 233). The
   wording follows the code. Manuscript line 1985 repeats the wrong wording; that is for the manuscript owner. Exact fix
   text in [experiments-discrepancies.md](experiments-discrepancies.md) items 1 and 2.
10. **Deviation items.** The current file cites items 1-16. The new file also cites 18 and 22-35 where they touch a
    row. Item 35 (model pinned without a live `connect`) is newer than the plan's list of 26-34.
11. **Line endings.** The committed `exp/briefs.json` matches its manifest hash. A `.gitattributes` rule
    (`text eol=lf`, commit f6e5d9cb1) gives every fresh checkout LF. Only a stale working copy from before that rule is
    CRLF. A note (section 3.1) tells a reader to hash the committed blob or a fresh checkout, so a re-check does not
    report a false mismatch.

Not changed: every X1-X7 number, interval and p value stays as recorded. No number was recomputed for this draft.
