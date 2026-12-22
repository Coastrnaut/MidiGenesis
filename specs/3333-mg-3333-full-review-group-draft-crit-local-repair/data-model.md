# Data model: MG-3333

## RoundResolution
- `resolved` (bool); `reason` (one of: "the round stored no version to compare", "the round's versions cannot be read",
  "the round changed no note in <bars>[ of track T]", "the deviation did not move toward the typical value (B to A)");
  `notesInBars` (count of changed notes in the cited bars).

## ReviewerDashboard (extended)
- `resolved`: citations resolved by a kept round (unchanged type).
- `notResolved`: `NotResolvedFinding {citation, round, reason}`; `text()` = "<metric> (<kind>) at <bars>[, track T]: cited by kept critique round <ref>; no longer flagged at this version, not counted as resolved: <reason>".
- `notResolvedCount()`; `countsText()` adds "; N no longer flagged but not counted as resolved".
