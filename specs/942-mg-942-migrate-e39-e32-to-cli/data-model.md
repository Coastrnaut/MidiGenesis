# Data model: E39 and E32 migration (MG-942)

## E39

| Entity | Fields | Rules |
|---|---|---|
| Primary | entry, key (`ENN.primary`) | members of claim-reason families `Cnn-Rn` of the frozen registry, family then member order, first occurrence only |
| Source | result.json (outcome, primary.estimate, primary.p_raw), manifest.json (raw_tables), raw.json | accepted only when raw.json exists, is listed with the same sha256 and has schema mg.multiverse.raw/1; else not_run with the old reason (order: not_representable, no recorded run, frozen outcome, no numeric estimate, no raw table, not listed, sha differs, not JSON, schema) |
| Declaration | mg.multiverse.declaration/1: entry, primary (key with `.` -> `_`), six dimensions (+ reference), resamples 1999, raw_sha256, min_clusters (when validated), failure_value | skipped dimension keeps only its frozen level |
| Summary | share, label, n, n_full, sampled, not_estimable_specifications, significant_share, median_effect, effect_range, most_influential_dimension, label_changes, classes, skipped_dimensions, zero_differences, substitute_test_level | label robust >= 0.9, fragile < 0.5, mixed otherwise; sign zero when abs(frozen) <= 1e-12 |
| Control | expected, label, share, most_influential_dimension | a wrong label voids the run |
| frozen-beside.json | schema mg.r6.e39.frozen_beside/1, note, family_table, family_table_sha256, rows, missing | read-only copy; never in result.json |
| Result | outcome (support / not_estimable), coverage, controls, not_run, family null, moves [], not_covered, zeros_note, primary (median share, per), secondary | no p-value |

## E32

| Entity | Fields | Rules |
|---|---|---|
| Recorded call | call number, unit, step (catalog, plant, album_create, add_track, duplicates, auto_album) | steps.json `calls[]`; same order and argv as the old script |
| Pair record | id, kind (positive, reuse, unrelated), song, fold (A/B), type, seed, excluded, score, ratios, reference, fingerprint | score = max ratio of guard value to provisional threshold (whole resemblance, span_max), 0.0 when no ratio; related_by_construction and out-of-24 pairs never built |
| Fold threshold | fold, k, reuse_flags, reuse_n, recall_calibration, candidates / reason | smallest k with reuse false-flag share <= 0.05, candidates = sorted distinct scores + inf |
| Album row | brief, guard (off/on), seed, flagged | flagged null when either call failed |
| Result | outcome (support / contrary / null / not_estimable / not_run), primary (estimate, interval, n, p_raw, test, mu, support_raw, false_flag_upper, mde, mde_rule, per_song, thresholds, missed_types, note), secondary, secondaries, reason / notes | as `grade` in the oracle |

## Shared

- steps.json (mg.entry.steps/1), recorded listing and manifest `recorded_inputs` block: MG-909 and D2.
- describe (mg.entry.describe/1): constants with `overridable` flags (RESAMPLES only), methods, deviations.
