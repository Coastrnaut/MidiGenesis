# Data model: MG-3016

AlbumRepair (added members):
- `satisfiedBefore`, `faultsBefore` (int): `current.satisfied`, `current.faults.size()` at the start of the pass; always set.
- `satisfiedAfter`, `faultsAfter` (optional int): `after.value().satisfied`, `after.value().faults.size()`; set only when a candidate was checked (not for lock, not for "no target", not for `!candidate[i]`).

AlbumRun: new `resultJson()` = `toJson()` with `repairs` replaced by the entries below; `toJson()` stays the `album_stop` record body.

Result entry (`AlbumRepair::resultJson()`): the six existing keys, then
- `name`: `failureCode(code)->meaning`; absent when `code` is "".
- `score_before`: {satisfied, faults}.
- `score_after`, `score_difference` ({satisfied: after-before, faults: after-before}), `kept` ("after" when accepted, else "before"): only with a candidate.
