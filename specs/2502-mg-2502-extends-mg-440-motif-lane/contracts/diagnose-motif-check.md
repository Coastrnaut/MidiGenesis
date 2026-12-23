# Contract: `evaluate.diagnose` motif check

Input: existing properties plus optional `motif_check` (boolean, default false).

Output when true: existing fields plus
`"motif_check":{"entries":[{"id","stored","derived","source"?,"relation"?,"also_matches"?,"status","occurrences","known","unknown_by_reason"?,"skip_reason"?,"lineage"}],"note"?}`.
When false or absent the output is unchanged (byte-identical).
