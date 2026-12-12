# Data model: Pack and clip placement check

## Pack (stems.json v3 subset read)
`ppq`; `tempos[{tick, us_per_quarter, bpm}]`; `meters[{tick, numerator, denominator}]`; `song{file}`;
`stems[{index, name, file|null}]`; `clips[{name, folder, start_tick, end_tick, length_ticks, files[{track, file}], empty[]}]`.

## Pack report
Top level: `schema_version` 2, `pack` true, `tempo_timesig_markers[{qn, bpm, timesig_num, timesig_den}]`, `tracks`.
Track: `name`, `items[]`. Item: `source` (pack-relative path), `position_qn`, `end_qn`, `is_midi`, `midi.note_list`
(MG-1088 note objects).

## Checks
| Check | States | Difference / info lines |
|-------|--------|-------------------------|
| roles | agree, DIFFER | `stem not imported: F`; `F imported N times`; `unknown source: F`; `song file imported with the stems: F`; `F on track "T", expected "N"` |
| one_origin | agree, DIFFER | `F: item starts at Q (tick T), pack origin 0`; note lines as MG-1088 |
| clip_intervals | agree, DIFFER | `F: item starts at Q, declared start Q (tick T)`; `F: item ends at Q, after the declared end Q`; note lines |
| clip_trim | agree, info | `clip C F: item ends at Q, declared end Q (trimmed by N ticks)` |
| single_conductor | agree, DIFFER | `tempo B BPM at Q QN appears N times`; `meter n/d at Q QN appears N times`; `extra marker at Q QN` |

## Planted cases (from the agreeing report)
| Name | Change | Expected |
|------|--------|----------|
| shifted_stem | Bass stem item position 0.0 → 0.5 | one_origin DIFFER |
| clip_start | Outro Bass clip item position 7.0 → 3.5 | clip_intervals DIFFER |
| duplicate_conductor | tempo marker at 3.5 listed twice | single_conductor DIFFER |
| wrong_track | Keys stem track renamed "Bass" | roles DIFFER |
| stem_not_imported | Bass stem item source renamed | roles DIFFER (not imported + unknown source) |
| trimmed_clip | Outro Keys clip item end 11.0 → 10.0 | clip_trim info, exit 0 |
