# Data model: MG-502 Compare metrics (derived, not stored)

## CompareMetricsRequest
candidates (1..8 distinct MG-363 record hashes), baseReference (default true), metrics (empty = every symbolic metric;
each must be a registered symbolic metric), style (optional; else the reference version's metadata style; else none),
localize (unset = default top three changed metrics; empty = none).

## ComparedColumn
label ("base" or "candidate N"), base flag, candidate record hash, task, role, provider profile, model label, mock flag,
version id, verified version hash, base version id, storedMeasuresAgree (unset when the record stored no measures).

## MetricComparisonRow
metric id, family, units, direction, confidence rule, target low/high and source (style:<name> | registry neutral range),
values per column {unknown, raw, normalized, confidence, explanation, fit below|within|above|unknown, delta (known pairs
only), deltaConfidence = min of the two}, changed (any delta != 0).

## LocalizedMetricFinding
column, metric, slice kind (bar|track|phrase), label, bars [start, end), track index, value, deviation, confidence,
advisory suggestion, note ids.

## MetricComparison
columns, rows, findings, localized metric ids, style + source, metric schema `mg.metrics.v1`, registered metric count,
basesDiffer, disclaimer, fingerprint = SHA-256 hex of the canonical JSON without the fingerprint field.
