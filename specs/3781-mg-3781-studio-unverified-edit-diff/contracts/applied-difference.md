# Contract: applied difference (MG-3781)

`appliedDifferenceText(check, base)`; empty when `check.unmet` and `check.notChecked` are both empty or the result is a
new song.

```text
Applied, not verified: section s2 "Chorus", bars 5-8.
02 Snare: 4 added, 8 removed, 0 changed
Not met: <clauses>
Not checked by the studio: <clauses>
```

- Whole-song change: the first line is `Applied, not verified: change to the whole song.`, followed by one
  `  affected: <occurrence> <lane> bars a-b` line per affected range before the lane lines.
- A lane line is listed when its counts are not all 0; `Not met` and `Not checked` lines only when they have clauses.
- Label `aiVerbDifference` (plain text, selectable by mouse and keyboard, accessible description "Difference of the last
  applied AI edit"), hidden while there is no difference. `AiVerbPanel::differenceText()` returns its text.
- After a later song change one more line: `The song has changed since this edit.`
