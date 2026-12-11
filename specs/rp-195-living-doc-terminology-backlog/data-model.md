# Data model: RP-195

## Editable file
- path (repository path), live_rows (RP-233 live text rows at 23c675bff), lines_before, lines_after (must be equal),
  lines_changed (from `git diff --numstat`, added = removed), status (`changed` / `unchanged` / `skipped`), skip_reason.

## Kept use (grouped per file in the record)
- path, reason: one of `record-name`, `dated-fact`, `quote`, `other-meaning`, `path`, `fixed-record`, `id`; rows (count).

## Changed line
- path, line number, old words, new words. Rule: every date, id, hash and path string of the old line is in the new line.
