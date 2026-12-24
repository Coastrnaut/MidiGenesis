# RP-315: do metrics stay stable under harmless changes, and was each defect found fixed?

2026-12-22 (EST). Research review of recorded offline results. No product program ran, no paid call was made, and no
frozen file or result was edited. Everything new here is exploratory and was made after the results were known.

**Acceptance (ledger):** "Per-metric TOST bounds from between-piece SD replace the 0.05 tolerance; E41, E49 and E51
defects each traced to a fix."

| Part | State |
|---|---|
| Bound for each metric | Proposed for 118 of 124 metrics. Not adopted: the size of the bound needs a ruling, and the product still uses fixed tolerances |
| Test against the bound | Done for the 8 metrics that failed in E41. The other metrics need a new offline run |
| E41 defects traced | 1 metric and 7 engines traced to a passed change. 7 metrics have no change and no ledger feature |
| E49 defects traced | None of 4. No fix found, and the failing texts were not saved |
| E51 defects traced | The reason E51 gave no result is a word mismatch in the analysis. It is still on main |

**Verdict: the acceptance is not met. RP-315 stays open.**

**TOST** means two one-sided tests: a change counts as harmless only if its whole 90% interval lies inside a bound set
beforehand (Schuirmann 1987, doi:10.1007/BF01068419; Lakens 2017, doi:10.1177/1948550617697177; titles checked in
Crossref, papers not reread). **SD** is the standard deviation.

**Files.** Script `rp315_bounds.py`, output `rp315-tables.txt` (called "tables" below), bounds `rp315-metric-bounds.tsv`,
all beside this file. Repeat from the repository root:
`python -I docs/lab/research-review-audit/rp315_bounds.py C:/GIT/MidiGenesis-out`. "Main" is origin/main at e6a6f24ae1.
Runs are in `C:/GIT/MidiGenesis-out/rc1/offline/`.

## 1. Bounds from the spread between songs

**What the 0.05 was.** One cell only: `rhythm.accent_alignment` when all velocities are multiplied by 0.82 (tolerance 0.05
in `E41-r2/E-41/counterexamples/rhythm.accent_alignment__velocity_scale.json`). MG-1058 removed it on main. Six other
velocity cells still share a fixed 0.02 (reason `v_corr`, `src/analysis/metric_relations_data.cpp:127`).

**Proposed rule.** Bound = 0.2 x the SD between songs. Each song counts once, as the mean of its 5 seeds. Data: the recorded
metric values of E17's default arm (24 songs, 5 seeds, no humanising).

- 118 of 124 metrics get a bound. 5 have no spread between these songs and 1 was never measured (tables, part 2).
- A fixed 0.05 is wider than the proposed bound for 71 of the 118, and 0.02 is wider for 22.
- For 11 of the 118, fewer than 20 songs have a value. They are marked in the bounds file.

**Limits.** The factor 0.2 is a convention for a small difference, not something measured here. With 24 songs the true SD can
be 0.78 to 1.40 times the estimate. The songs are the project's own test songs, not a sample of music.

## 2. The eight metrics that failed in E41, tested on songs

E41 stops at the first failing case and records no size of change on real songs. So the eight metrics were rewritten from
their formulas and applied to E17's 120 recorded MIDI files. The rewrite gives the product's recorded value in 120 of 120
files for all eight. Then the change was applied and tested per song (tables, part 3).

| Metric | Change | Mean change [90% interval] | Bound | Inside | Files over the bound |
|---|---|---|---|---|---|
| `rhythm.accent_alignment` | velocity x0.82 | -0.0254 [-0.0348, -0.0160] | 0.0306 | **no** | 71 of 120 |
| `rhythm.metric_accent_alignment` | velocity x0.82 | +0.0001 [-0.0000, +0.0003] | 0.0264 | yes | 0 of 120 |
| `expression.dynamic_arc_fit` | velocity x0.82 | +0.0010 [+0.0002, +0.0018] | 0.0042 | yes | 10 of 120 |
| `groove.accent_agreement` (19 songs) | velocity x0.82 | +0.0156 [-0.0012, +0.0325] | 0.0778 | yes | 16 of 95 |
| `expressive.velocity_contour_correlation` (18 songs) | velocity x0.82 | +0.0010 [-0.0015, +0.0036] | 0.0829 | yes | 0 of 90 |
| `expressive.accent_consistency` | velocity x0.82 | +0.0005 [-0.0006, +0.0016] | 0.0262 | yes | 0 of 120 |
| `melody.phrase_development` | 1 or 3 bars later | -0.0568 [-0.1087, -0.0048] | 0.0773 | **no** | 52 of 120 |
| `melody.phrase_development` | 2 bars later | 0 | 0.0773 | yes | 0 of 120 |
| `seam.density_step` | 1, 2 or 3 bars later | +0.1668 [+0.1459, +0.1878] | 0.0335 | **no** | 120 of 120 |

- **The rule changes a verdict.** With a bound of 0.05, `rhythm.accent_alignment` would pass this test. With its own bound it
  fails.
- **Five of the six velocity failures are small on real songs.** E41's failing cases had 3 to 8 notes after shrinking.
- **An average can hide single files.** `expression.dynamic_arc_fit` passes, yet 10 of 120 files move by more than its bound.
  A check should report both.

## 3. Defect trace

### E41 (8 metric relations, 7 engines)

| Defect | Cause | Traced to |
|---|---|---|
| `rhythm.accent_alignment`, velocity | The formula grows with velocity, so "unchanged" was a wrong promise | MG-1058, pass. It changed the promise, not the metric |
| The other five velocity metrics | Velocities are rounded to whole numbers. Shown for `expression.dynamic_arc_fit`: 0.1686 becomes 0.3094 with rounding and stays 0.1686 without (tables, part 1). Inferred for the other four | nothing |
| `melody.phrase_development`, bar shift | Two-bar phrases are counted from bar 1 of the file (`src/analysis/analysis.cpp:387`), so a shift by an odd number of bars regroups the melody | nothing |
| `seam.density_step`, bar shift | Only a boundary at tick 0 is skipped (`src/analysis/metric_seam.cpp:136`). After a shift, the silence before the song counts as a section change | nothing |
| 7 engines, transposition | They depend on a fixed pitch range or grid | MG-884, pass. All 7 still fail; each has a written exemption with a checked limit (`tests/r6/metamorphic/engines/verdicts.json`) |

Main still promises "unchanged" for both bar-shift metrics (`metric_relations_data.cpp:168` and `:287`) and repeats the
promise for the newer `melody.phrase_development_v2` (`:322`), which uses the same formula per lead track.

### E49 (4 sentences the grammar allows but the parser rejects)

- All four come from the uniform arm: seeds 20261204, 20261235, 20261246 and 20261296, case numbers 131, 125, 80 and 139
  (`E49-r2/E-49/counterexamples.json`).
- The texts were not saved (`document` is null) and the tool does not shrink them, so the cause is unknown.
- No ledger feature names them. MG-805 and MG-3418 are open but do not ask for a fix.

### E51 (theory checkers)

**Why E51 gave no result.** The analysis looks for test passages labelled `negative`
(`tools/evidence/entries/e51.cpp:482`). The labels say `hard_negative`: 240 for each of the 9 rules, and none says
`negative` (tables, part 4). So the analysis counted 0 hard negatives, and the control that flags everything looked
perfect. With the right word, that control's precision falls to 0.500 on eight rules and 0.667 on cadences, below the 0.90
bar, as intended.

The product's own counts already include the hard-negative passages: no false alarm and no miss on any rule. So a corrected
analysis would probably reach the registered "support" outcome. That is a forecast, not a result. E51 stays "not estimable".

**The 419 "product errors" are not product errors.** In all 419 the product had answered "outside my scope: notes off the
grid" for that rule. The analysis ignores that answer (`e51.cpp:583`). The recorded plan (deviation-log.md, line 18) asked
for songs without humanising, but none of the 72 note exports used `--humanize off`.

**57 of 72 song checks were refused**: 30 for overlapping notes in one voice, 27 because the version 1 check
accepts only 4/4. The product's note export writes files that this check does not accept. This comparison therefore says nothing about real songs.

None of this is traced to a fix. MG-808 passed on 2026-12-22 with the wrong word still on main.

## 4. What is needed to close RP-315

1. **Ruling (research lead).** Is the bound 0.2 x the between-song SD? What should apply to the 5 metrics with no spread
   (suggested: exact equality) and to the 11 with fewer than 20 songs (suggested: descriptive only)?
2. **New offline run, 0 USD, for all metrics.** Fix the bounds file by hash first. Use the same 24 songs and 5 seeds. Apply
   each declared change to each song and save the metric before and after. Test the mean change per song (TOST, 5% each side)
   and also report the share of files over the bound. Controls: a metric that reads no velocity must show 0 change, and
   `expression.velocity_range` must fail under velocity x0.82. If either control goes wrong, the run is void. The
   census command `studio validity metamorphic` takes no songs, so engineering must first add saved before and after values.
3. **E49.** Rerun the four seeds on the recorded build (3190b5597) with the text saved, then fix the parser or the grammar.
4. **E51.** Fix the points below, then analyse again as a new entry. The old result stays as it is.

## 5. For engineering

| Place (main) | Problem |
|---|---|
| `tools/evidence/entries/e51.cpp:482` | Compares with `negative`; the labels say `hard_negative`. Add a test that fails when 0 hard negatives are counted |
| `tools/evidence/entries/e51.cpp:166` | Once 482 is fixed, any finding on a hard negative counts as a false alarm, even a correct one. Some cadence hard negatives expect a finding |
| `tools/evidence/entries/e51.cpp:583` | Ignores "outside my scope" answers and calls them product errors |
| `scripts/experiments/e51/analysis.py:70` | Note export without `--humanize off` |
| `src/theory/checkers_voice.cpp:627`, `:657` | The version 1 check refuses 19 of the 24 songs as the product itself exports them |
| `src/analysis/metric_seam.cpp:136` | Counts the start of the first section as a boundary when the song does not start at bar 1 |
| `src/analysis/analysis.cpp:387` | Phrases are counted from the start of the file, not from the first section or note. If kept, correct `metric_relations_data.cpp:168` and `:322` |
| `src/analysis/metric_relations_data.cpp:127` | One tolerance of 0.02 for six metrics; replace after the ruling |

A changed metric formula needs a new metric version, because recorded results use the old one.

## Not checked

- No program ran, so no fix was tested, and the four E49 texts were not rebuilt.
- E41's own generated cases were not repeated. Rounding as the cause was replayed for one of the five velocity metrics.
- "No ledger feature" means that a search of main's ledger for the metric, engine and entry names found none. A fix under
  other words could be missed.
- 73 further E41 pairs were never checked by the tool (`E-41/result.json`, `unchecked`), 44 of them because it
  cannot reorder sections.
- The Linux and macOS repeats of these entries were not read.

## Research lead rulings, 2026-12-22

- **Bounds:** 0.2 times the between-song spread is accepted as an exploratory default. It was chosen after the data were seen, so it
  may not support a pass in a study of record. That needs bounds fixed before the run.
- **No bound for some metrics:** the 5 metrics with no spread and the 11 with fewer than 20 songs get no bound and read "not estimable".
- **E51:** the label fault was checked in the code (e51.cpp:482 against validity.py:1466) and is stated in the paper. The recorded outcome stays.
  A corrected analysis is a new, exploratory entry, run only after engineering fixes all four points in the table above.

## Fixed bounds and defect trace, 2026-12-24 (EST)

Documents only; no program ran. **Bounds.** Before any new run, the bounds are fixed in
`C:/GIT/MidiGenesis-tmp/research-r/R185/bounds.tsv` (sha256 7422f8b0173ae72b9058c1743af25b6e44da75a0baa8836e8d80b19a87df1985,
in `bounds.sha256`). It lists all 153 metrics of the 22 December run. 107 have a bound of 0.2 times the between-song SD
(E17 default arm, 24 songs, each the mean of 5 seeds), copied unchanged from `rp315-metric-bounds.tsv`. 46 have none:
5 have no spread between songs (exact equality only), 1 gave no value, 11 have fewer than 20 songs (not estimable, ruling of
22 December), and 29 were not in E17's recorded metric set. The factor 0.2 is still a convention chosen after E17 and E41 were
seen. A later run must cite this hash. **E51's label word.** The analysis compares `polarity` with `negative`
(`tools/evidence/entries/e51.cpp:482`); the labels say `hard_negative` (240 per rule, 9 rules, none `negative`). This is
unchanged on main at cda50b932c. **Defect trace** (`R185/defects.tsv`, main cda50b932c). Traced to a passed change: E41
`rhythm.accent_alignment` (MG-1058, a changed promise) and the 7 engines (MG-884, exemptions, not fixes). Traced to pending
ids: `voice.parallel_perfect_rate_v2` (MG-4178) and the promises for `audio.transient_density`, `groove.accent_agreement` and
`expressive.velocity_contour_correlation` (MG-4232). MG-1407 gave fuzz findings a code and a name, but `studio mgl fuzz`
still prints neither, nor the text. No fix and no id: `melody.phrase_development` and `_v2` and `seam.density_step` (bar
shift), `tension.resolution_lag` and `rhythm.groove_consistency` (silence), the four E49 rejections, and all five E51 points
(e51.cpp:482, :166, :583, analysis.py:70, checkers_voice.cpp:627/:657). MG-808 passed with them in place. **RP-315 stays open**:
the bounds are fixed, but the bar-shift, silence, E49 and E51 defects have no engineering id.
