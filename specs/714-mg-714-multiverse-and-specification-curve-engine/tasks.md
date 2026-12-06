# Tasks: Multiverse and specification-curve engine (MG-714, R6-125)

**Input**: spec.md, plan.md, data-model.md, contracts/multiverse.md, research.md, quickstart.md
**Tests**: required (test-first); named test `governance.r6_multiverse`.

## Phase 1: Setup

- [X] T001 Register `governance.r6_multiverse` (`python -I tests/r6/stats/test_multiverse.py --evidence .autonomy/evidence/MG-714/multiverse-selftest.json`, pass line `r6_multiverse: OK`) in tests/governance/CMakeLists.txt and add test_multiverse.py to the stats entry of tests/r6/end_user_paths/honesty-reasons.json

## Phase 2: Foundational

- [X] T002 Write the planted tables and declarations (robust, fragile under one unknown-value policy only, mixed, a reference dimension, a declaration above 512 specifications, refusal cases) with their expected labels in tests/r6/stats/multiverse_reference.json
- [X] T003 Add `sign_test`, `permutation_test` (sign-flip of the mean, `random.Random(seed)` passed explicitly) and the `zero_method` ("wilcox" default, "pratt") of the signed-rank computation to scripts/experiments/stats.py, default results unchanged

## Phase 3: User Story 1 - A primary carries its robustness label (P1)

**Independent test**: planted robust / fragile / mixed tables receive their labels.

- [X] T004 [US1] Tests first in tests/r6/stats/test_multiverse.py: robust >= 0.9 labelled `robust`; fragile (effect only under one unknown-value policy) labelled `fragile` and never `robust`; mixed labelled `mixed`; reference dimension recorded per specification; sign_test, permutation_test and Pratt values against hand computations; a no-usable-unit specification is not estimable and does not agree; the whole run happens with socket creation and subprocess start replaced by functions that fail (offline, no CLI run, FR-003/FR-010)
- [X] T005 [US1] Implement declaration validation ("names and options from the allowed vocabulary", "exactly one preregistered option"), enumeration, `analyse_specification` (plan A1-A3), `specification_curve` (summary shares, median and range, most influential dimension, label per A6/A8) and `robustness_label` in scripts/experiments/stats.py

## Phase 4: User Story 2 - The frozen primary is never changed (P1)

- [X] T006 [US2] Tests first in tests/r6/stats/test_multiverse.py: hash every file of a planted results folder and its parent before and after the command; result.json byte-identical; only `multiverse-<primary>.json` and `.svg` new; `--out` outside the folder exits 2 and writes nothing; the curve has no multiverse p field and states the frozen primary stays the reported result; raw sha256 mismatch, missing raw, unknown option, missing preregistered mark and frozen-estimate conflict each exit 2 and write nothing; the curve JSON and SVG hold no absolute path; two runs of the planted folder give byte-identical files (FR-009)
- [X] T007 [US2] Implement the `multiverse` sub-command of scripts/experiments/stats.py (`python -I scripts/experiments/stats.py multiverse <results_dir> --declaration FILE [--out SUBDIR]`) with the refusals of contracts/multiverse.md and `curve_svg` (string-formatted SVG)

## Phase 5: User Story 3 - Large multiverses are sampled reproducibly (P2)

- [X] T008 [US3] Tests first in tests/r6/stats/test_multiverse.py: above 512 exactly 512 specifications, the preregistered one included, two runs byte-identical; at most 512 the full factorial
- [X] T009 [US3] Implement `sample_specifications` (plan A4, `random.Random(20261203)`) in scripts/experiments/stats.py

## Phase 6: Polish

- [X] T010 Multiverse paragraph in scripts/experiments/README.md; pins classes for the new files (no new hash literal: `cmake -DCHECK_PINS=ON -P cmake/goldens_update.cmake` prints pins: OK)
- [X] T011 Test-count check `ctest --preset agent-ninja-release -N -R "^(governance\.r6_multiverse)"` gives Total Tests: 1; run it and governance.r6_stats_* (parity, effects, power, tost) green
- [X] T012 Evidence under .autonomy/evidence/MG-714/ (command, exit code, log sha256, revision); `grep -c "\- \[ \]" specs/714-*/checklists/*.md` prints 0

## Dependencies

T001-T003 before the stories; US1 (T004-T005) before US2 (T006-T007, the command uses the curve) and US3 (T008-T009); polish last. T002 and T003 are [P]-able (different files) but kept serial for simplicity.

## Implementation strategy

MVP = US1 (labels on planted tables); then the command and its write rules (US2); then sampling (US3).
