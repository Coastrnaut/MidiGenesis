# Research: MG-3016

- Decision: read "repair report" as the album run's `repairs`. Rationale: it is the repair list with a score that decides acceptance and lacks it in the result; the revise arm already reports initial and final distance (src/cli/studio/studio_auto.cpp:935-943). Alternatives: the chart repair loop (no score), the plan repair report (no score).
- Decision: name = taxonomy meaning. Rationale: the frozen table (mg-763/1) already holds one meaning per code; no new wording.
- Decision: score = (satisfied checks, located faults), the pair `betterScore` compares. Rationale: it is what the loop uses; one number would hide the tie-break.
- Decision: new `resultJson()` instead of changing `toJson()`. Rationale: `AlbumRepair::toJson()` feeds the `album_repair` records and `AlbumRun::toJson()` the `album_stop` record; changing it would change record bytes and chain hashes (FR-005).
- Decision: `kept` derived from `accepted`. Rationale: an accepted repair replaces `current` (line ~649), every other keeps it.
