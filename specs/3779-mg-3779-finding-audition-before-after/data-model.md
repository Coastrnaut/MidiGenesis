# Data model: MG-3779

**FindingAudition** (mg_core shell): `status` (planned | refused), `code` ("" or the repair's code), `message`,
`original` (the song), `repaired` (the copy, only when planned), `diff` (the repair's change text), `startBar` (1-based bar
of the finding's start tick), `lastBar` (1-based bar of end tick minus one, >= startBar), `location` (locationText), and
`text` (one sentence: code, location, bars, change). Refused when the repair is refused, or the finding has no tick span
(endTick <= startTick, code finding.no_location).

Panel states: empty (no findings, button disabled) -> listed -> loaded (A/B pair at the finding) | refused (sentence,
controller untouched).
