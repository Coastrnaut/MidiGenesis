# Critique statement splitter checks (MG-723, R6-158)

What this is: the checks of the critique statement splitter.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the tests are named below.

The splitter (`include/midigenesis/orchestration/critique_check.h`) cuts critique text into atomic statements and
records their parts (number and written precision, registry metric or unrecognised phrase, locator, direction,
hedge, cited fact ids, checkable and reason). It labels no support; the MG-741 matcher does.

- `core.r6_critique_splitter` (`splitter_check.cpp`): the frozen MG-701 set (R6-211), read only through
  `tests/r6/critique/validation_set/manifest.json` (every file hash checked; a planted mismatch and a missing file are
  refused naming the file). Every one of the 600 statements must split into exactly one statement with the recorded
  parts; each song's statements joined into one paragraph must split back into the same count and order; two runs
  must be byte-identical; the embedded alias table must equal `scripts/experiments/critique_templates.json`.
- `core.r6_critique_splitter_real_recall` (`real_recall_check.cpp`): recall on the real stored critiques of the
  MG-672 subset (`tests/r6/critique/stored/manifest.json`, n = 6 items from 2 critique texts; small n, reported as
  is). References come from the cited fact ids only, never from hand labels. The report goes to the build tree
  (`<build>/r6_critique_splitter/real-text-recall.json`); only `--write` updates a committed copy here. The recorded
  MG-642 stage files are local, gitignored evidence: where they are absent the check prints
  `skip: recorded critique sources not available (...)` and writes nothing.

Privacy: the report and logs hold item ids, hashes, model and date labels, fact ids and counts, never reply text.
Offline, no model call, 0 USD. `critique_set.h` is the manifest-checked loader shared with the MG-741 matcher check.
