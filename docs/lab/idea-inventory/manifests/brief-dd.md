# Deferred direct-read slices (dd-s32..dd-s43)

Same rules as manifests/brief-dr.md (read it, and everything it names), with one change: the paid-run closeout fill is committed (bd38525d0), so the deferral for outcome-bearing content is lifted. Read every file in your manifest directly at pin f91f77541 (`git show f91f77541:<path>`), every line 1..end in consecutive ranges, no sampling, no counting of repeated lines, no field or template views, no filtering. Large JSON may be pretty-printed with `python -I -m json.tool`; the receipt says so.

Ideas are about product, process or evidence gaps. Never copy result values (scores, rates, p-values, costs, counts of outcomes) into idea rows; describe the gap instead. Funding and spend proposals get no idea rows. Holdout boundary, steer.md/codex exclusions and git grep exclusions as in brief-base.md.

Crosswalk columns per brief-crosswalk.md, using main's ledger copy named in the LEDGER SOURCE note of brief-xw.md (scope AND acceptance read before any `a:`).

Part folder: parts/dd-sNN/ (coverage.tsv, receipts.tsv, ideas.tsv, missing.md, checkpoint.txt). ID block: dd-s32 = R-IDEA-43200..43299, dd-s33 = 43300.., up to dd-s43 = 44300..44399. Helpers named dd-sNN-* only. No commits. Report in under 15 lines.

Lead ruling 16:55 EST: the OUTCOME-BLIND never-read list in brief-base.md (rulings-2026-12-10.md, steer13/, run outputs, results/ folders) is lifted for dd slices only, because those files are on the deferred list and the fill is committed. The other exclusions still hold: holdout, steer.md, codex-wave/exchange, reader-receipts, docs/lab/owner, .specify/feature.json. Never copy result values.

Lead note 17:05 EST (rulings-2026-12-10.md section 38): git pathspec excludes can leak on this Git build. After every git grep or git ls-files, also pipe the output through `grep -v -i holdout` so no holdout path or line is ever printed.
