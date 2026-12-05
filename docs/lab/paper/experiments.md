# Experiments: inventory (RP-028), runs (RP-030) and analysis (RP-032)

Repository evidence only. None of it is literature, and none of it fills an evidence slot in the assertion outline.
Every number below comes from files under `out/paper-exp/run1/` (gitignored), produced by the scripts in `exp/`
under the internal [preregistration.json](preregistration.json) (committed at 8e671c2c, 11 minutes before the first
run; no external registry). Deviations are in [deviations.md](deviations.md). Corrections and post hoc, exploratory
analyses added after the adversarial review ([adversarial-review.md](adversarial-review.md)) are marked **post hoc**;
their scripts are `exp/posthoc_*.py` and their outputs are in `out/paper-exp/run1/posthoc/`. No X experiment includes
a language model; X1-X7 test the deterministic substrate (engines, compiler, workspace, metrics).

## 1. Evidence classes

| Class | Items | Status in the paper |
|---|---|---|
| **Confirmatory (this paper, preregistered, offline)** | X1-X7 all run | Reported as results, with their limits |
| **Prior-protocol computational** | MG-286 offline benchmark (A1 vs A0 opposite to the preregistered H2); MG-287 validity study (11 failures) | Reported as prior negative results, with source paths (baseline.md §4.2) |
| **Exploratory provider logs** | MG-286 real arms, MG-375, MG-607, P1a (Qwen Q1-Q4, Claude C1-C2) | Exploratory system observations (feasibility, failure modes, cost); never confirmatory |
| **Exploratory lab** | P0 EP pilot, parameter sweep, song trials, MCP trial | Exploratory; the planner in P0 was this research session (Claude Code), not an in-app provider |
| **Excluded** | Owner listening and ratings, human-study tooling | Out of scope (no human-participant evidence) |
| **Blocked arms** | Direct-notation LLM vs MGL+engines (RQ01), roles vs generalist (RQ04), LLM tool-grounded diagnosis (RQ05), matched Claude vs Qwen (RQ11), album plan (RQ18; no longer blocked by software: an album layer was merged after the pinned build, MG-629/630, pass at the batch gate on main ef73eb90, 2026-12-03; not evaluated), and the deferred RQ09, RQ10, RQ19 tests | Listed in preregistration.json; need a provider cap, a product feature or more harness work |

## 2. Setup
- **Source:** pinned at f30c9b8d. The worktree builds equal the pin for every source path (deviations.md item 4).
- **Binaries:** `midigenesis.exe` sha256 `d5590d71…f67b7`; `midigenesis_ws.exe` sha256 `69333a75…e83371`. Both are
  Release builds, MSVC, Qt 6.11.1, Windows 11 x64.
- **Network and spend:** no network and no provider for any X experiment.
- **Briefs:** 24 held-out briefs (`exp/briefs.json`, generator `exp/briefs.py`, seed 20261203), frozen before the first
  run.
- **Command log:** 1,096 logged commands (336 for X1/X2, 144 for X3, 616 for X5-X7), all with exit code 0. Each is in
  `attempts*.jsonl` with its arguments and wall time. Total logged CLI wall time is 26.8 s. X5-X7 also ran each of
  its 360 `analyze` commands a second time, unlogged and with the return code unchecked, and all X6/X7 values come
  from those runs (deviations.md item 9). X4 logged 2,387 workspace requests (132 s).

## 3. Results

### X1 Determinism (RQ20; supports system-specific statements under C03-R4 and C20-R1; C01-R3 was rescoped to prose-to-targets)
- `generate --prompt` repeated in a second process gave byte-identical MIDI in **72 of 72** (brief, seed) pairs
  (Wilson 95% interval 0.95-1.00).
- `mgl compile` of 20 lab MGL fixtures at seeds 1-3 was identical in **60 of 60** pairs (0.94-1.00).
- The canonical note events were identical in all of these pairs.
- Seed sensitivity: all 24 briefs gave 3 distinct outputs for seeds 1-3.
- **Scope:** this is determinism for a fixed build, input and seed on one machine. It says nothing about cross-machine,
  cross-compiler or LLM-dependent outputs. No environment perturbation was tried. LLM results are recorded, not
  reproducible, and repetition on one machine is not replication, robustness or correctness. <!-- node: C20 -->

### X2 Brief-constraint adherence, prose vs structured (RQ01 and RQ17, offline path)
- Every scored constraint was satisfied in both arms on all 24 briefs × 3 seeds.
  - Tempo, key and metre: 24 of 24 per arm at seed 1 (Wilson 0.86-1.00).
  - Prose arm across all seeds: metre and duration within ±10% in 72 of 72.
- Paired difference: 0 for every brief (Wilcoxon: no non-zero differences, p = 1).
- **Interpretation:** a ceiling effect (deviations.md item 6), partly by design: the brief metre is the preset metre,
  and tempo and key reach the structured arm as flags. The arms are tied on the scored attributes.
- **Post hoc (exploratory; `posthoc_genre.py`, deviations.md item 12):** genre was not scored. The prose arm produced
  the requested preset in 6 of 24 briefs at seed 1 (Wilson 0.12-0.45; 18 of 72 over seeds 1-3); the other 18 fell back
  to `progressive_trance`. The structured arm got 24 of 24. Exact McNemar b = 18, c = 0, p = 7.6e-6; difference 0.75,
  Newcombe paired 95% 0.51-0.88. The offline parser reads tempo, key, metre and duration from the template, not genre.
- **Post hoc Newcombe intervals** for the preregistered secondaries (deviations.md item 11): tempo, key and metre at
  seed 1 each have difference 0, 95% -0.138 to 0.138.
- In the structured arm the metre is fixed by the preset, and duration has no flag. That arm's durations (for
  example 77.8 s for a 180 s request) are the preset defaults, and duration was never scored there, as preregistered.
- **Not shown:** adherence for free-form prose or for LLM plans. The P1a pilot found the opposite failure in the LLM
  plan path (a default 120 BPM line overriding the prose tempo, since fixed in 08892d1e). That is exploratory.

### X3 Parameter control (RQ16, RQ03)
- **`density` (6 strategies, all `contour_*` lead engines):** 6 of 6 have Spearman ρ ≥ 0.8 between level and notes
  per bar (ρ 0.88-0.89; Wilson 0.61-1.00).
  - `density` is an integer parameter (min 1, max 4). The mapped levels 1.6, 2.2, 2.8 and 3.4 were truncated to 1, 2,
    2 and 3, so levels 0.4 and 0.6 produce identical output, and level 4 was never sampled (deviations.md item 13).
    Means over strategies: about 3.3, 6.3 and 9.35 notes per bar.
  - The earlier "step function" reading was an artefact of this truncation. The test does not establish whether
    `density` is a fine-grained control.
  - **Post hoc (`posthoc_x3_levels.py`, pinned binary, offline):** integer levels 1-4 give 4 distinct outputs per
    strategy (about 3.2-3.5, 6.1-6.6, 9.2-9.5 and 12.0-13.0 notes per bar; ρ 0.97-0.98). The change over the sampled
    levels is 12-51 times the pooled between-seed SD.
- **`energy` (6 drum strategies; exploratory, deviations.md item 2):**
  - Notes per bar: ρ ≥ 0.8 in only 1 of 6 (ρ 0.26-0.89). The changes are small (1-19% of the starting density), for
    example `drums_rock` goes from 13.6 to 14.6 notes per bar. The ρ endpoint ignores magnitude: the one "passing"
    strategy, `drums_ambient_pulse`, changes by 0.125 notes per bar (2%), while `drums_four_on_floor` changes by 2.2
    (19%) and "fails".
  - Mean velocity: ρ ≥ 0.8 in 0 of 6.
  - **Post hoc:** every energy value from 0 to 0.5 gives identical output in all six strategies; 11 values from 0 to
    1 give 2-4 distinct outputs per strategy.
  - Measured in isolated 8-bar previews, `energy` is a weak, thresholded control of density and does not control
    velocity.

### X5 Roundtrip compile → decompile → compile (RQ08)
- **MGL-authored fixtures:** identical canonical note events in 19 of 20 (median preserved fraction 1.0, minimum
  0.993). The decompiler writes recorded engine output back as explicit notes, so this mostly tests explicit-note
  serialisation.
- **Projects made by `generate` (not MGL-authored):** identical in only 2 of 24 (median preserved 0.954, minimum
  0.938).
- **Overall:** 21 of 44 identical (Wilson 0.34-0.62).
- **Post hoc (`posthoc_x5_losses.py`, deviations.md item 14):** across the 23 non-identical roundtrips, 2,521 note
  events were lost and none added. All 2,521 overlap another note of the same pitch on the same track (16 in
  `02_long_watch`; 302 in B01). The decompiler drops them with a warning `mgl.decompile.overlap` whose counts sum to
  exactly 2,521. The run log kept only 300-character tails, which cut that warning off; the earlier explanation
  (recorded engine tracks, metadata, chord splits) was wrong. Full messages were re-captured with the pinned binary
  (decompiled files byte-identical to the run's in 44 of 44).
- **Not run:** the preregistered MIDI export and re-import roundtrip and the tempo and metre map comparisons.
- **Scope:** differences are enumerable for this decompiler and metric; a deterministic or lossless roundtrip is not
  claimed. <!-- node: C08 -->

### X6 Metric behaviour under predeclared perturbations (RQ13; replication of MG-287 tests on new material)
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

### X7 Pareto vs a single score (RQ14)
- For each brief, the pool was 10 seeds of the prose arm, scored on 5 objectives.
  - Non-dominated candidates per brief: median 8 of 10 (range 5-10).
  - **Of the non-dominated candidates, a mean 0.68 lie outside the composite score's top 3** (cluster-bootstrap 95%
    interval 0.64-0.71).
- Composite ranking against 200 random weightings per brief: median Kendall τ 0.42. In 62% of draws τ was below 0.5.
- Pairwise objective correlations within a brief are near zero (median |ρ| ≤ 0.22). The largest is between chord-tone
  ratio and groove consistency (median ρ -0.22; post hoc bootstrap 95% of the median -0.29 to -0.13).
- The composite is the `analyze` composite with a fixed genre weight profile; 190 of 240 used `progressive_trance`.
- **Post hoc references (`posthoc_x7_null.py`, deviations.md item 16):**
  - Random-ranking expectation for the ND fraction outside a top 3 of 10: 0.70. Permutation null (20,000 draws, seed
    1): mean 0.700, 95% 0.663-0.737, P(null ≤ 0.680) = 0.15. Floor (top 3 all ND): 0.59.
  - τ of two random weightings of the five objectives: median 0.56. Composite vs equal weights: median 0.47.
- **Interpretation:** nearly every candidate is non-dominated. The composite's top 3 keeps ND candidates at the rate
  of a random ranking, so the 0.68 endpoint does not show that the scalar discards trade-offs. The τ endpoint compares
  a fixed composite with weighted sums of five other objectives (moderate agreement), not the composite's dependence on
  its own weights, which were never varied.
  - It does **not** show that Pareto search finds better music. <!-- node: C14 -->
  - Having most candidates non-dominated also limits how useful Pareto filtering is on such small pools.

### X4 Transactional edit safety (RQ07)
Scripted through the shipped `midigenesis_ws command` (`exp/x4_run.py`) on 8 workspaces (B01-B08 prose, seed 1),
10 cases per class per workspace. Every edit in every class is the same velocity change to one note, so the classes
differ only in the fault.

| Class | n | Refused, state unchanged | Wilson 95% | Refusal |
|---|---|---|---|---|
| Stale base revision | 80 | 80 | 0.95-1.00 | exit 7 `ws.service.stale` (80) |
| Locked track | 80 | 80 | 0.95-1.00 | exit 7 `ws.service.locked` (80) |
| Invalid content | 80 | 80 | 0.95-1.00 | exit 4 `ws.command.param` (56), exit 5 `ws.envelope.ids` (24) |
| Control (valid edit) | 80 | 80 accepted, state changed | 0.95-1.00 | - |

- All 41 lock-setup steps succeeded, and `validate` returned 0 for every workspace at the end.
- No AI actor or actor distinction; one command-line principal. Fixed class order (control, stale, invalid, locked), so
  all controls ran before any lock existed and false refusals under locks are untested. `x4_run.py` was committed
  after the run (deviations.md item 8).
- Stale edits are whole older scores plus one change, so any check refuses them; locks are a flag inside the
  submitted score.
- Cluster-level result: 8 of 8 workspaces with every case refused, Wilson 0.68-1.00 (the Wilson 0.95-1.00 above
  treats 80 sequential cases as independent; deviations.md item 15).
- Deviation 7: dangling track or note references cannot be written, because an edit replaces the whole score. The
  invalid class therefore uses unallocated note ids, duplicate note ids and duplicate track ids (10 types, fixed from
  the validator code before the run, by the agent that ran it; the harness itself was committed only after the run,
  deviation 8, so this is not externally verifiable). If only exit codes 5 and 7 counted as refusals, the invalid class would be 24 of
  80. The 56 exit-4 cases are out-of-range field values (schema or range checks, not semantic faults); they return
  `ok: false` with an explicit code, which meets the preregistered rule.
- **Scope:** single-process, sequential commands on one machine. Concurrent writers, crash recovery and the GUI and
  MCP paths were not tested here. Refusal holds only at the granularity checked, and the cost in refused valid
  proposals is unmeasured. <!-- node: C07 -->

## 4. Exploratory provider observations (not confirmatory; one run per cell)
P1a on the four "Lantern Hours" briefs ([../p1/RESULTS.md](../p1/RESULTS.md) on main):
- **Qwen 3.8-27b (local, before EP-25):** 2 of 4 plans refused after one repair; 0 of 2 at the briefed tempo; 0 role
  tool calls; reasoning was 94% of output.
- **Claude Opus 5.5 (effort medium, after EP-25):** 2 of 2 plans accepted on the first attempt at the briefed tempo and
  length; 31 and 36 role tool calls; 1.21 USD for both songs.

MG-286, MG-375 and MG-607 are summarised in baseline.md §4.3. None of these is a matched comparison.
