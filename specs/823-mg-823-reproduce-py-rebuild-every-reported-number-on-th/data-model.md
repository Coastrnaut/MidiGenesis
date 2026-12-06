# Data model: reproduce

- **Report** (`midigenesis.r6.reproduce.v1`): outcome (`reproduced` | `differs` | `wrong_build`), build_check {ok,
  reason}, run (run folder name), pipeline (run-all outcome), compared {entries, files, lines}, first_difference,
  differences [Difference], timing [Difference], volatile_ignored (count), not_committed [file], classes {timing_keys,
  timing_entries, volatile_keys}.
- **Difference**: where (`E-NN/result.json`, `E-NN/manifest.json`, `claim-table.md`, `tables/<id>.md`), path (JSON
  path or `line N`), committed, rebuilt, class (`exact` | `timing`).
