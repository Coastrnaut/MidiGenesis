# Contract: the mapping table

`docs/lab/round6/experiments-path-map.md` holds a Markdown table with columns `Old path | New path | Reason`, one row per
distinct old path (longest paths first so a prefix rule cannot shadow a longer one), a "Rules" section (research D1-D4)
and a "Kept occurrences" section listing every `scripts/r6/` string left in generated output with its reason (frozen
entry, dated record, engineering-kept key). The one-off rewrite helper reads the table rows; engineering reuses the same
table for its plan.
