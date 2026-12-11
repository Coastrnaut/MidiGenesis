# w3-fix2 missing and partly-done ideas (pin f91f77541)

Scope: full reads of rev17-edits.json (all 59 records, old and new text), rev17-findings.csv (all 151 lines) and rp-189/inventory.tsv (all 1422 rows), which w3-s17 and w3-review-audit had read only in part. Almost every request in rev17-findings.csv already has a row from w3-fix (rev08-toulmin.json) or w3-review-audit; those are listed as dup-of in receipts.tsv. rev17-edits.json and inventory.tsv add no new idea.

## Checking timing in exported MIDI
- R-IDEA-13200 (partly): pickup and metre are handled and tested inside the compiler; no independent onset and bar check over exported MIDI for swing and quantization, and no shifted/unshifted pair test.

## Role agents
- R-IDEA-13201 (partly): role locks and register advice exist, but false refusals and out-of-role "semantic escapes" are not counted per role.
