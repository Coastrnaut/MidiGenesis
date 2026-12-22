# Group a: metric validity, uncertainty and reporting (15 items)

2026-12-22 (EST). Code read on origin/main 39b9708eaf. Everything is **by reading** unless it says "computed", which
means a small script over result files already recorded. No product program, test or model was run. One row per item:
`rp-loop-a.tsv`. Counts: 5 covered, 5 duplicate, 3 needs-engineering, 2 needs-run.

## Real gaps

**1. The 39 metrics "invalid until fixed" after E64 are mostly one import problem, not 39 broken metrics (computed).**
In the recorded E64-r2 cells, re-saving a MIDI file or a project moved no metric in any of 24 songs. All 39 moved only on
the first step from plan to MIDI, in 10 songs. In 9 of them the imported file is scored on a different melody track than
the plan, because a MIDI file did not keep track roles and the importer guesses them from the program number
(`inferRole`, src/midi/smf.cpp:667). The other moves, in main-13 and main-15 (main-15 has both), come with changed note
durations at the same note count; shortened same-pitch overlaps are the likely cause, not confirmed. Main can now keep
roles and chords in the file (`--song-marks`, MG-1527 and MG-1532, pass), but it is off by default
(studio_album_export.cpp:1350).

**2. Two commands can give two composite scores for one song.** `studio analyze --composite` uses `computeMetrics`
(studio_album_export.cpp:600); legacy `analyze` uses `computeMetricsLegacyV1` (src/cli/main.cpp:985, :1096). The help
says they are equal (:1407, :1443). The only equality test uses a techno song and reference.mgl, not a song with
missing inputs.

**3. Fake normal values remain** (src/analysis/analysis.cpp). A song with nothing to measure still reads as known:
register_collisions 0 (:470) and density_balance 1 (:477) with one pitched track; stepwise_ratio 0 when the melody never
moves (:372); energy_arc_fit and dynamic_arc_fit 0.5 when a series is flat (:504, :509); harmonic_rhythm_regularity 1
with one chord (:351). MG-3527 fixed four others; MG-1105 (pending) names only energy_arc_fit and role_separation.

**4. An uncalibrated line drives repairs.** The chord-fit line 0.5 is marked "uncalibrated"
(adherence_instrument.cpp:550), yet autonomy_loop.cpp:263 uses it to call a track unsatisfied and repairable.

**5. One seed is too noisy for six metrics (computed).** Seed SD from E09-r2 `per-metric.json` (24 briefs x 20 seeds)
against the exploratory bound in `rp315-metric-bounds.tsv`. Seeds needed = (seed SD / bound) squared, rounded up, so that
the standard error of the mean is no larger than the bound. A smaller gap on fewer seeds should read "inconclusive".

| Metric | Seed SD | Bound | Seeds needed |
|---|---|---|---|
| expression.velocity_arc | 0.0086 | 0.0021 | 18 |
| voice.unresolved_tendency | 0.0705 | 0.0297 | 6 |
| song.hook_recurrence | 0.0616 | 0.0391 | 3 |
| development.repetition_balance | 0.0687 | 0.0552 | 2 |
| expression.dynamic_arc_fit | 0.0052 | 0.0042 | 2 |
| voice.outer_contrary_motion | 0.0401 | 0.0326 | 2 |

The other 112 metrics that have a bound stay under it.

## Engineering tasks (no id found, except that MG-1105 names energy_arc_fit)

1. **Composite wording (RP-474).** Print the metrics version beside the composite in both commands and correct the two help
   texts. Do not change legacy values; the Music lane reads them. *Test:* a one-track song without leaps; both outputs name
   their version, and the help no longer claims equality. *Planted failure:* the version field removed.
2. **Placeholders (RP-713).** Add @2 metrics for the six in gap 3 that return unknown with a reason; old ids stay as they are
   because the CHART reads some of them. *Test:* one fixture per case expects unknown, plus one ordinary song whose @2 and old
   values are equal. *Planted failure:* the old fallback put back in one metric.
3. **Chord-fit line in repairs (RP-704, waits for RP-354).** Until the line is calibrated, autonomy reports chord fit as
   advice and starts no repair from it alone. *Test:* a track at 0.45 with all else satisfied causes no repair.
   *Planted failure:* the old hard check restored.
4. **"Depends on" label (RP-602).** Each metric card says surface, declared plan, or estimated chords or key; estimated ones
   show the known analyser accuracy or "not measured". *Test:* every registered metric has the field.
   *Planted failure:* a new metric without it.

## Run protocols (offline, no spend, a released `studio` binary named by sha256)

1. **RP-313, 19 planted pairs.** Input: fixtures C01..C19 written exactly as in
   `rp211-metric-falsification-residue.md`, hand-counted first. Command: `studio analyze --all --mgl <fixture> --seeds 1
   --json`, each of 38 files twice (76 calls). Pass per pair: the two repeats are equal and B - A moves in the stated
   direction by more than 1e-9. Report all 19; an unknown value is a failure of that pair.
2. **RP-601, does the order hold when seeds double?** Input: the 4 plans in tests/fixtures/album. Command: `studio analyze
   --all --mgl <plan> --engine-mode default|boundary-aware --seeds <list> --json`, with seeds 7101-7110 and then 7101-7120
   (16 calls). I did not verify that `--seeds` and `--engine-mode` may be combined; if refused, stop and report. For each
   metric and plan, take the sign of the difference in means. Pass: the sign is the same at 10 and 20 seeds wherever the
   gap is above the RP-315 bound. Differences under the bound are "inconclusive" and counted apart.
3. **E64 cause check (for RP-315, new entry, never a change to E64).** Input: the 24 songs of E64. Export each plan to
   MIDI with and without `--song-marks`, seed 20261203, then analyse plan and files (48 exports, 72 analyses). Pass: with
   marks, no metric moves in the songs other than main-13 and main-15. The build differs from E64's, so compare only
   within this run.

## Papers

- manuscript.md:1089 (E64) gives as its limit "Some moves are default values returned after re-import". None of the 206
  recorded song-by-metric moves behind the 39 is such a default; the values are real measurements, mostly of another melody
  track. Lines :158 and :1099 are correct counts but read as if the metrics themselves were unstable. Suggested addition:
  "Re-saving a MIDI file or project moved none; the 39 moved on the first export from a plan, mostly because track roles
  were lost."
- manuscript.md:1779-1783 says "124 metrics in the current registry"; main now has 153. Give the date or build.

## Not checked

- Nothing was executed, so test names are quoted as present in the source, not as passing.
- Audio descriptors on a SoundFont render (one clause of RP-713), compiler realisation with outside extractors (RP-565),
  the per-metric eligible count in RP-637, and the playable-range and paired-encoding clauses of RP-602.
- RP-682: no fixture found for "a rock section without a cadence is not flagged".
- "No id found" means a text search of the engineering ledger, which can miss a differently worded id.
