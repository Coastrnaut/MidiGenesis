# Data model: RP-223

## Wave list (`rp-223/wave-N.txt`)
- One line per source: `<source path> -> <target path>`. At most 15 lines, at most 3 distinct targets.
- Rules: every source is research-owned, class living, action merge, 0 code readers, not protected, not PARKED.

## Wave record (`rp-223/wave-N-record.md`)
- Per source: source path, target path, target section heading, source lines before and after (after is 1), target
  lines before and after, readers updated (path and count of links changed), mentions not updated (path and reason).
- Wave summary: files changed, 0 deleted, protected-overlap check result, code-reader check result, broken-link check
  result.

## States of a source
merge-listed (inventory) -> in wave list -> merged (content in target, body is pointer) -> retired by RP-194 after X06
(not in this feature).
