# Contract: documents (MG-3706)

Field tables are in [data-model.md](../data-model.md). This file fixes the rules a reader can rely on.

1. All JSON is written with sorted keys, LF line ends, numbers with up to 17 significant digits (round-trip), and a
   trailing newline, so equal inputs give equal bytes.
2. `mg.range_declaration/1`: refused (`range.declaration`) when a metric repeats, a side is not lower/upper, a reason is
   empty, or the sha256 differs from the manifest entry `analysis.range.declaration-v1`.
3. Statistics fields consumed (contract offered to MG-3705): the per-genre and per-metric fields listed in data-model.md
   for rotation 0 (fit folds 1-4). Missing → `range.statistics_field` naming genre, metric and field.
4. `mg.range_screen/1`: every declared metric appears once, in declaration order; `kept_order` has 3..8 entries or the
   record says `no_profile` with the reason.
5. `mg.range_profile/1`: loaded by `weightProfileFor("range-<genre>")` from its manifest resource
   `analysis.profile.range-<genre>-v1`; terms 3..8, widths > 0, sides lower/upper; anything else →
   `score.unknown_profile` naming the reason. `profileVersion` returns `range-<genre>-v1`.
6. Composite report for a range profile: `{profile, version, sha256, kind: "range", mapping, disclaimer, terms: [{metric,
   side, bound, width, value|null, unknown, score}], composite, unknown_terms, coverage}`.
7. `variants.tsv`: header comment lines, then one row per (source, op, seed) sorted by source sha256, op, seed.
