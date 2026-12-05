# Tasks: Round 6 plan paths to the flat experiments folder (RP-182)

**Input**: spec.md, plan.md, research.md (D1-D5), data-model.md, contracts/path-map.md, quickstart.md

## Phase 1: Setup

- [X] T001 Record the before-state in gitignored `out/rp182/`: every distinct `scripts/r6` path in research-owned
  `docs/lab` files (not `docs/lab/engineering`) at 46411ebe3 with the files naming it (`inventory.json`), the 42 entry
  hashes of `docs/lab/round6/experiments-r6.md` (`hashes-before.json`) and each feature's batch and position from
  `docs/lab/round6/ledger-proposal.json` (`batches-before.json`)

## Phase 2: Foundational

- [X] T002 Write `docs/lab/round6/experiments-path-map.md` per contracts/path-map.md: one row per inventory path
  (`Old path | New path | Reason`, longest first), new path one of the five modules, `evidence.py`, `studio.py`,
  `validity.py`, `eNN/analysis.py`, a flat data file, `tests/r6/<area>/`, `dropped` or `to C++` (research D1, D2);
  sections Rules, Kept occurrences, Batch report

## Phase 3: User Story 1 - prompts name only scripts/experiments (P1)

**Independent test**: outside frozen entries and dated records, regenerated plan files name no `scripts/r6/` path.

- [X] T003 [US1] Write the one-off helper `out/rp182/rewrite.py` (`python -I`, gitignored) that reads the table rows and
  rewrites `docs/lab/round6/tools/*.py` and `docs/lab/round6/tools/blocks/*.py`, skipping entry strings of
  `r6_experiments.py` (frozen) and lines that are dated records (research D4); report every skipped occurrence
- [X] T004 [US1] Dedupe each feature's file list after mapping in `docs/lab/round6/tools/build_proposal.py` (keep first
  occurrence, order otherwise unchanged; FR-008); `dropped` paths are removed from lists
- [X] T005 [US1] Regenerate with `python -I docs/lab/round6/tools/build_proposal.py` twice (byte-identical) and run
  `python -I docs/lab/round6/tools/validate_round6.py` (0 errors)

## Phase 4: User Story 2 - frozen entries unchanged (P1)

- [X] T006 [US2] Add the dated preamble note (Conventions section, outside every `## Exx` block) pointing to the table, in
  the generator source that writes `docs/lab/round6/experiments-r6.md`; compare entry hashes with
  `out/rp182/hashes-before.json` (42 of 42 equal)

## Phase 5: User Story 3 - auditable mapping (P2)

- [X] T007 [US3] Compare batches with `out/rp182/batches-before.json`; started features (MG id in `mg_order`) keep their
  batch (change the mapping otherwise); list every changed feature in the table's Batch report (FR-010); fill the Kept
  occurrences section from `git grep -n "scripts/r6/" -- docs/lab/round6 docs/lab/eng-support`
- [X] T008 [P] [US3] Switch the live paths `docs/lab/eng-support/cli-scriptability.md:140` and
  `docs/lab/eng-support/tools/rp169_report.py:112` (comment/text only) per the table, or a dated note where the target
  never existed

## Phase 6: Polish

- [X] T009 Update `docs/lab/paper/ledger.json` RP-182 (done, evidence), `specs/rp-182-experiments-paths/status.md`, tick
  tasks, run /speckit-converge, commit and push to `origin research/paper`, message engineering the table path and commit

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007; T008 after T002; T009 last.
MVP: T001-T005 (prompts usable by engineering agents).

## Implementation notes (2026-12-05)

- T002: `bench/` maps to `evidence.py` (its Python aggregates bench reports) and `grammar_diff.py` to
  `tools/repo_check/checks/mgl_grammar_diff.cpp` instead of the first draft's "dropped"/"to C++" placeholders.
- T003: frozen entry text built from shared constants in `blocks/a10_recorded_llm.py` (E56-E59, E63) uses
  `REC_FROZEN`/`HATTR_FROZEN`, so the entries keep their frozen paths.
- T007: batches changed (56 → 58) when shared modules counted as file conflicts; both conflict functions now ignore the
  five shared modules, which restores 56 batches and the same `mg_order` (FR-010). The validator's research-input list
  gained `experiments-path-map.md`.
- T004: the dedupe sits in `F()` of `docs/lab/round6/tools/r6_features.py`, where every feature's file list is built,
  so `build_proposal.py` and the validator both see the deduplicated lists.
