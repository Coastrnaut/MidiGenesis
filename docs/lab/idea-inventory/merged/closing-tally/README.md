# Closing tally: format and normalisation rules (research and engineering, 2026-12-11)

## Files

- **`research-current.tsv`**: one row per research finding unit, holding its current class after every pass.
  - Columns: `unit_id unit_kind class item_or_route source summary`.
  - `unit_kind` is `row`, `residual` (a c-theme split) or `child` (an inferred b row from the none/b rule).
- **`bnew-keys-N.tsv`**: research's merge keys for the b:new units.
- **`eng-*.tsv`**: engineering's rows and keys, in the same columns. Engineering adds `source_keys`.
- **`e4-queue-join.tsv`**: engineering's E4 queue (eng-e4-queue.tsv, 174 entries) joined to Codex's E4 index
  (reader-receipts/codex-e4-review-queue.tsv, 441 rows, blob 8883ea4e) by draft or group id, controls-001 line and
  source path:line. 376 rows both, 65 codex-only (57 research amendments, 8 existing controls verified by reading),
  0 eng-only. AC-count differences are explained in the note column (AM-1061-RC planted arms, AM-1155-DISPATCH,
  RAM-3-02 and RAM-3-11 fixture arms).
- **`e4-review-split.tsv`**: proposed reviewer for each of the 441 rows, one reviewer per row, never the author.
  Codex 210 (S1 entries Codex already commented, S2 predicted controls, S3 unreviewed cluster drafts);
  Claude research reader 159 (S4 engineering amendments, S5 lead proposal groups); Claude engineering 72
  (S6 groups without criteria: write the cases, S7 research amendments, S8 second reading of existing controls).
- **Class values:**
  - `a(i+ii)`, `a(i only)`, `a(i)` (covered by a passed item; needs a test check);
  - `record`, `b:id`, `b:new`, `r` (research ledger, with item_or_route = RP id);
  - `c`, which means no destination.

## Key columns (every keyed file)

`unit_id label actor action preconditions artifact acceptance key not_a_feature source_keys`

## Normalisation rules

1. **Case and punctuation.**
   - Everything is lower case, except item ids (MG-669), format names in `acceptance` (MusicXML, SMF) and file names.
   - No trailing full stop.
   - Inside a field, use `;` only as the list separator. Use no tabs and no `|` anywhere except in `key`.
2. **`label`:** one value from this controlled list. A label is for navigation only and never a reason to merge.
   `export provenance-audit provider-privacy budget-cost workspace-locks gen-harmony gen-melody gen-rhythm-drums gen-bass
   arrangement-structure evaluation-metrics lab-experiments cli-mcp gui-studio docs-process release-build research-method`
3. **`actor`:** `musician`, `operator`, `researcher` or `system`.
4. **`action`:** free text, at most 8 words, starting with a verb in the base form ("export", "refuse", "record", "show").
   - The object comes after the verb, with no articles: `export song as musicxml`, not `Exports the song to MusicXML`.
   - Use the product's own nouns: song, track, section, take, plan, brief, candidate, revision, provider call, run, attempt.
5. **`preconditions`:** free text, `-` if there are none.
   - With several, sort them alphabetically and join them with `; `.
   - Each one is a short state: `sharing off; tool loop on`.
6. **`artifact`:** the thing that changes or is shown, at most 6 words.
   - For files: the file name only, no folder or path (`export_report.json`, `audit.jsonl`).
   - For screens: `<screen> screen` (`studio screen`).
   - For CLI output: `cli <command> output` (`cli evaluate output`).
   - For data fields: `<file or record>.<field>` (`attempt.sampler`).
7. **`acceptance`:** the observable check, at most 15 words. State the pass condition, not the test name.
8. **`key`:** `label|action|artifact`, built from the normalised fields above. Spaces become `-`; `|` is the separator.
   - Two units merge only when the key is equal **and** `preconditions` and `acceptance` match in meaning (Codex 11.7.97).
   - An equal key with different acceptance is two candidate features: the merge pass adds a suffix `#2`.
9. **`source_keys`:** every merged source's four-part key `path:lines:reader:id`, joined with `; `, so source ids are kept as aliases.
10. **`not_a_feature`:** `no`, or `yes: <reason, at most 10 words>`. Research questions, records and owner decisions are `yes`.

## Worked example

```
unit_id     R-IDEA-22627:child
label       provenance-audit
actor       system
action      record call duration per provider call
preconditions  provider call made
artifact    audit.jsonl
acceptance  each provider call row has a millis field greater than 0 in the export golden
key         provenance-audit|record-call-duration-per-provider-call|audit.jsonl
not_a_feature  no
source_keys docs/lab/...:L1-L2:research:R-IDEA-22627
```
