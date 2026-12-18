# Contract: `resources/analysis/statistics/lakh-genre-statistics-v1.json`

Canonical JSON (mg_evidence pretty form): sorted keys, two-space indent, LF, final newline. Statistics rounded
half-away-from-zero to 6 decimals and written as the shortest repr of the rounded value, `-0` as `0`; counts are integers; a missing statistic is `null`. No time stamp, host, path or
identifier.

```text
{
  "schema": "mg.lakh.genre_statistics",
  "schema_version": 1,
  "interpretation": "Distributions of MIDI metrics over human-written Lakh transcriptions matched to the MSD. Not a quality measure.",
  "rules": {"file": "research-lakh.md", "sha256": "<whole file>", "frozen_sha256": "4478ee85…", "sections": ["1","2","7","8","10"]},
  "inputs": {"corpus_sha256":…, "selection_sha256":…, "table_sha256":…, "rest_table_sha256": null|…,
             "cd2c_sha256":…, "cd2_sha256":…, "lastfm_export_sha256": null|…},
  "scorer_sha256": …,
  "computed_utc": "<--computed-utc>",
  "quantile_rule": "hyndman_fan_7",
  "lead_rule": "<--lead-rule>"|null,
  "attribution": [
    {"id":"S1261","name":"Lakh MIDI Dataset","licence":"CC-BY 4.0","cite":"Raffel 2016"},
    {"id":"S1262","name":"Million Song Dataset","cite":"Bertin-Mahieux et al. 2011"},
    {"id":"S1263","name":"tagtraum genre annotations (CD2C, CD2)","licence":"research-only, non-commercial","cite":"Schreiber 2015"},
    {"id":"S1264","name":"Last.fm dataset for the MSD","licence":"research only, strictly non-commercial","cite":"Bertin-Mahieux et al. 2011; Last.fm dataset web resource"}
  ],
  "selection": { …selection.json counts, copied…, "score_failed": n },
  "labels": {"cd2c_labels": [...], "T1": n, "T2": n, "T2_with_minority": n, "T3": n, "unlabelled": n,
             "artist_keys": n, "artist_keys_multi_label": n},
  "metrics": ["<id>", ...],                       // every metric column, table order
  "genres": {
    "<Label>": {
      "genre": "<Label>",
      "status": "profile"|"descriptive"|"count_only",
      "eligible": bool,                           // status == profile
      "thin": bool,
      "tier": "T1"|"T1+T2"|"T1+T2+T3"|null,       // the chosen tier set
      "expected_tier": "T1"|"T1+T2"|"descriptive"|null,
      "n_by_tierset": {"T1": n, "T1+T2": n, "T1+T2+T3": n},
      "n": n, "n_artists": n,
      "quantile_rule": "hyndman_fan_7", "computed_utc": …,
      "stats": {"<id>": Stat, ...} | absent for count_only,
      "t1_only": {"n": n, "stats": {...}} | absent,
      "rotations": [Rotation x5] | absent unless eligible,     // rotation r holds out fold r
      "lead_median_pitch_p50": x|null | absent unless eligible, // rotation 0 fit files
      "spearman": {"<a>|<b>": rho|null, ...} | absent unless eligible  // rotation 0 fit files, a < b
    }
  },
  "all": {"n": n, "n_artists": n, "by_tier": {...}, "stats": {...}},
  "all_lakh_full": {"n": n, "bootstrap_unit": "file", "stats": {...}} | absent,
  "lastfm": {"note": "research statistics only, strictly non-commercial (S1264)",
             "rule": "val >= 0.5 x strongest, top 3, >= 3 tags, conflict excluded",
             "funk": Set, "industrial": Set, "conflict": n} | absent
}

Stat     = {"n_known": n, "n_unknown": n, "unknown_share": x, "mode_share": x|null, "lead_rule": "<name>"|null,
            "p5": x|null, "p25": …, "p50": …, "p75": …, "p95": …,
            "p5_ci": [low, high]|null, "p25_ci": …, "p50_ci": …, "p75_ci": …, "p95_ci": …}
            // quantiles and CIs null when n_known < 2; populations under 100 files carry no Stat (counts only)
Rotation = {"rotation": r, "held_out_fold": r, "fit_folds": [the other four], "n_fit": n, "heldout_n": n,
            "fit_too_small": bool,
            "stats": {"<id>": Stat + {"heldout_known": n, "heldout_below_p5": n, "heldout_above_p95": n}}
                     | absent when fit_too_small}
Set     = {"n": n, "labels": {"<Label>"|"unlabelled": n, ...}, "tiers": {...}, "stats": {...} | absent when n < 100}
```

Never present: per-file rows, paths, file names, MD5s, track or song ids, titles, artist names or keys.
