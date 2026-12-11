# Research: RP-225 decisions

- **D1 Port list.** Decision: by folder from the Round 8 plan text: R8F33 `docs/lab/paper/exp/stats.py`; R8F35 with
  B28 `docs/lab/round6/tools/**`; R8F36 `docs/lab/paper/tools/**`, `docs/lab/paper/exp/**` (X1-X8), `cookbook/`,
  `params/`, `songs/`, `songs2/`, `ep-pilot/`, `p1/`, `mg621-sentence/`, `keep_songs.py`; the Ableton script under
  `docs/lab/engineering/owner-tools` is engineering-owned and moved by the plan. Rationale: the plan's census does not
  exist yet. Alternative: wait for that census (alloc note 10); rejected for the census itself, kept for the edits.
- **D2 Hash pins.** Decision: search every tracked file (holdout excluded) for the first 16 hex characters of the
  script's sha256. Rationale: records cite full or 16+ prefixes; a 16-character match by chance is negligible.
- **D3 Code readers.** Decision: fixed-string search for the script's path in tracked files under `src/`, `tools/`,
  `tests/`, `scripts/`, `cmake/`, `.github/`. Lower bound: relative imports are not found.
- **D4 Thresholds.** Decision: long function over 50 lines; branchy at 15 or more decision points (if, loop, try,
  with, except, each extra boolean operand, conditional expression, comprehension clause). Same as RP-226 so engineering
  sees one standard.
- **D5 In use before X06.** Decision: conservative (spec clarification); the README lists for each eligible script the
  file that names it as a step, if any.
- **D6 Engineering-owned.** Decision: `docs/lab/eng-support/**` and `docs/lab/engineering/**` (RP-189 "engineering
  decides"); listed, never edited.
