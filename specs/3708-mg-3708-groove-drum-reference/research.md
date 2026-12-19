# Research: MG-3708

## R1 Drum part rule
- Decision: channel index 9 or role Drums/Percussion, song order.
- Rationale: the MIDI loader (src/midi/smf.cpp) already gives channel-10 tracks role Drums; project files carry roles.
- Alternatives: channel only (misses project-file drum tracks on other channels); role only (misses a channel-10 track
  whose role was edited).

## R2 Window extraction
- Decision: bars from the source TimeMap; window k covers bars [kN, (k+1)N); tempo changes inside the window and the
  tempo in force at its start are copied with ticks shifted; meter changes shifted by kN bars; notes by onset; duration
  clipped at the window end; sections clipped and shifted, metadata kept, controls of the drum tracks kept by tick.
- Rationale: the rhythm metrics build their grid from bar 0 of the TimeMap, so the window must start at bar 0 with the
  right meter; tempo matters for ms-based statistics and for metrics that read seconds.
- Alternatives: keep the source TimeMap and offset notes (grid would start at the wrong bar's meter); overlapping
  windows (research asked for non-overlapping).

## R3 Equality with `analyze --all`
- Decision: the row is computed by `registryReport` on the extract; the test saves the same extract with
  `saveProject` and runs `midigenesis analyze --all` on it.
- Rationale: a project file stores the composition exactly (canonical JSON), so the loader returns the same object.

## R4 Roland-to-GM map
- Decision: the page's GM Mapping column; 22 and 26 ("N/A") drop; the other 20 page pitches map to themselves.
- Rationale: research's plan says "the page's published table ... no GM equivalent are dropped, and counted". The drop
  count is reported, so its effect (these are hi-hat edge hits) is visible.
- Alternatives: the page's "Paper Mapping" (9 classes) would merge sounds the metrics distinguish; not research's plan.

## R5 Statistics
- Decision: `xstats::quantile7` and `xstats::clusterBootstrapCi` (statistics module, MG-899) with 2,000 resamples, seed
  3708, level 0.95; clusters = files; each style separately.
- Rationale: quantile7, drawIndices and limits are the statistics module's (the stats.py port).
- Implementation note: the module's clusterBootstrapCi draws two stages (files, then windows inside each drawn file);
  the spec asks for all windows of each drawn file, so the stats step draws files only (drawIndices) and takes the
  percentile limits with the module's `limits`. Each style and metric uses its own substream of seed 3708
  (`<style>/<metric>/<statistic>`), so adding a metric never moves another's CI.

## R6 Descriptive statistics
- Decision: a core unit computes, per window extract, the addendum's values; the stats step reopens each listed file,
  builds the same extract (map, windows) and pools: ghost share, gap and hat IQR as per-window values (median, P5, P95);
  microtiming pooled over onsets per instrument group and 16th position (n, mean, SD in ms, SD with n-1, null for n<2).
- Rationale: these numbers are not registered metrics, so they cannot come from the batch table.
- Offsets in ms use the window TimeMap: seconds(onset) - seconds(nearest 16th tick).

## R7 Where the files live
- Decision: map and statistics file under resources/analysis/statistics/ (the folder MG-3705 also uses); the list, the
  counts and both window tables stay in MidiGenesis-tmp.

Map file pinned (T001): resources/analysis/statistics/groove-roland-to-gm.tsv, sha256
`dd2ce5075e5194905ee60bdc987225d0e80142dec5476278bb9ac7ffe30e567b` (LF bytes; .gitattributes keeps LF).

## R8 Research rulings of 2026-12-18 (via the lead)

1. Membership count. Research's plan counted 53 funk beats; the reference scores 39. Step by step, from info.csv
   (primary style = text before `/`, beat_type `beat`):

   | Step | Funk beats | Per drummer |
   |---|---|---|
   | 1 info.csv funk beats | 53 | drummer1 12, drummer5 4, drummer7 15, drummer8 22 |
   | 2 eval_session repeats excluded | -12 | 3 each of drummer1, 5, 7, 8 |
   | 3 listed | 41 | drummer1 9, drummer5 1, drummer7 12, drummer8 19 |
   | 4 shorter than one 4-bar window (onset bars 1-3) | -2 | drummer7 2 |
   | 5 scored | 39 (562 windows) | drummer1 9, drummer5 1, drummer7 10, drummer8 19 |

   The 107 funk fills are separate files and are never scored (fill/beat file ratio only). The same steps are written
   per style under `counts.membership` of the statistics file.
2. Metrics. All 9 named rhythm metrics are in the file (`metrics` and every style's `stats`); none was dropped. The lead
   report quoted 4 of them as examples. rhythm.measured_swing_ratio is known in only 61 of the 562 funk windows (its own
   unknown rule); the other 8 are known in all 562.
3. Citation wording for any doc or report: "compared with 39 funk beats played by 4 session drummers in the Groove MIDI
   Dataset (Gillick et al. 2019, CC BY 4.0; S1265)", never "unlike funk". Two limits stand beside every number: (a) 4
   drummers is a very small reference; (b) human performance versus composed (quantised) charts. No pass/fail and no
   score is built from it. The file carries `citation_wording`, `limits` and `use`.
4. Intervals: file-cluster bootstrap (R5), labelled rough in `method.bootstrap.label` (files resampled within only 4
   drummers).
5. Visibility: not shown to Music until v4's edit passes and blind set are hashed (`visibility` in the file; the lead
   controls when the branch reaches main).

## R9 Research acceptance fixes of 2026-12-18 (reporting only)

- Drummer imbalance: drummer8 gives 19 of the 39 reference files. Every share carries the per-drummer reference files and
  windows and a leave-one-drummer-out sensitivity (all drummers, so d1, d7 and d8 as asked, plus d5 with 1 file). The
  "mostly one drummer" label uses the largest drummer by reference windows, so the rule names d8 here without a
  hard-coded name. The citation sentence lists the labelled metrics.
- Unknown screen: a reference unknown share above 10% makes the metric "not applicable"; rhythm.measured_swing_ratio
  (501 of 562 unknown, 89%) is reported that way instead of as a share of 0.000.
