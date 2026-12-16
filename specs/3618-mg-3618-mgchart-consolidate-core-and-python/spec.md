# MG-3618 · Consolidate MGChart validation in C++ and move the experiment Python (F11)

Programme row F11. Owner decision 115, 2026-12-16; owner decision 109 (the MG-3605 Python moves under scripts/experiments as short readable experiment steps; no CLAUDE.md change; MG-1084 follows the same rule).

## Scenarios

1. (P1) An operator runs the offline MGChart package after the move. The same commands give the same exit status, JSON, paths and failure messages as at F03.
2. (P1) A maintainer runs the hosted suite. No Python remains outside the allowed places and the no-Python-tooling check passes unchanged.
3. (P2) One extraction misbehaves. It is rolled back on its own; the others stay.

Edge cases: a helper import that no longer resolves; a missing optional dependency; the four operator utilities (register_queue, calibrate_queue, calibration_status, recover_calibration) that the packaged copy list does not include; a historical failure that the F03 fault pack records and that must not be confused with current behaviour.

## Requirements

- FR-1. Shared chart validation (source digests, scope, event checks, receipt checks) lives in the Qt-free C++20 core and is reached through `midigenesis` commands. The Python steps call those commands instead of repeating the logic.
- FR-2. The 17 MG-3605 Python modules (calibrate_queue, calibration_status, catalog_review, chart_review, deliver_review, experiment, morph, morph_stdio, queue_evidence, queue_render, queue_store, recover_calibration, register_queue, review_audio, review_evidence, review_queue, review_summary) and their Python tests move under scripts/experiments as short readable steps.
- FR-3. No Python stays under scripts/ outside scripts/experiments or under tests/cli. The governance.r6_no_python_tooling check passes with no change to its rules.
- FR-4. The packaged offline folder (`mg_offline_experiment`) keeps its entry-point names, so operator commands keep working.
- FR-5. The F03 fault pack runs on the old package before the first extraction and on the new layout at each compatibility boundary. Historical failures are reported apart from current behaviour.
- FR-6. Each extraction is one commit that can be reverted alone.
- FR-7. The inventory lists all 17 modules with their supported entry points and states which are installed by default; listing a module does not imply it is installed. No private assets, permissions or workstation settings are bundled.

## Success criteria

- SC-1. All 17 modules run through their supported entry points from a clean checkout with exit status, JSON, paths and failures equal to F03.
- SC-2. The no-Python-tooling check passes on Windows and Linux CI with its allow-list unchanged.
- SC-3. Reverting any single extraction commit leaves the F03 comparison green.
- SC-4. The portable path still runs without a DAW.

## Assumptions

Dependencies: MG-3617 (F10 capability interface) and MG-3610 (F03 baseline and fault pack). MG-1084 (pending no-Python policy) applies the same rule later.
