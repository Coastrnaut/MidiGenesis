# Contract: `resources/analysis/statistics/groove-drum-reference-v1.json`

Canonical JSON: sorted keys, two-space indent, LF, final newline; numbers rounded half away from zero to 6 decimals;
missing statistic `null`. No path, file name, time stamp or per-file / per-window value.

```text
{
  "schema": "mg.groove.drum_reference", "schema_version": 1,
  "interpretation": "descriptive reference; not a profile, gate, score term or target",
  "allowed_claim": "the funk 200's drum parts sit inside or outside the range of N human funk beats by 4 drummers on metric M",
  "citation_wording": "compared with N funk beats played by D session drummers in the Groove MIDI Dataset (Gillick et al. 2019, CC BY 4.0; S1265)",
  "limits": ["4 drummers is a very small reference", "human performance versus composed (quantised) charts"],
  "use": "no pass/fail and no score built from it",
  "visibility": "not shown to Music until v4's edit passes and blind set are hashed",
  "attribution": [{"id": "S1265", "name": "Groove MIDI Dataset", "licence": "CC BY 4.0",
                   "cite": "Gillick, Roberts, Engel, Eck and Bamman, Learning to Groove with Inverse Sequence Transformations, ICML 2019"}],
  "inputs": {"research_sha256", "zip_sha256", "drum_map_sha256", "funk_status_sha256", "groove_scorer_sha256", "funk_scorer_sha256"},
  "method": {"window_bars": 4, "quantile_rule": "hyndman_fan_7", "bootstrap": {"cluster": "file", "stage": "one (all windows of each drawn file)", "label": "rough: ...", "resamples": 2000, "seed": 3708, "level": 0.95}},
  "counts": {"drummers": {"<drummerN>": {"beats", "fills", "fill_beat_ratio", "eval_excluded"}}, "styles": {...},
             "eval_excluded", "files_failed", "dropped_notes",
             "membership": {"<style>": {"1_info_beats", "2_eval_session_excluded", "3_listed", "4_failed_shorter_than_one_window", "5_scored", "scored_by_drummer"}}},
  "metrics": ["rhythm.syncopation", ...9],
  "styles": {"funk|soul|hiphop|rock": {"role": "reference|neighbour|descriptive", "files", "drummers", "windows", "thin",
             "stats": {"<metric>": {"n", "unknown", "median", "p5", "p95", "median_ci", "p5_ci", "p95_ci", "drummer_medians"}}}},
  "funk200": {"files", "windows", "files_failed", "reference_by_drummer": {"<drummer>": {"files", "windows"}},
              "largest_drummer", "sensitivity_label",
              (each metric also: "status": "share|no range|not applicable (unknown on P% of reference windows)",
               "reference_unknown_share", "reference_by_drummer", "leave_one_drummer_out": {"<drummer>":
               {"reference_files", "reference_windows", "outside", "move"}}, "label": "mostly one drummer"|null), "metrics": {"<metric>": {"n", "unknown", "below_p5", "above_p95", "outside"}}},
  "descriptive": {"label": "human performance; the charts are quantised by design; not a target",
                  "fill_beat_ratio": {"<drummerN>": number|null},
                  "styles": {"<style>": {"files", "ghost_share", "velocity_gap", "hat_velocity_iqr": {"n", "unknown", "median", "p5", "p95"},
                                         "microtiming_ms": {"kick|snare|hat": [{"position", "n", "mean", "sd"} x16]},
                                         "non_4_4_onsets"}}}
}
```

Drummer ids are the dataset's own labels (`drummer1`..`drummer10`); they are not personal data.
