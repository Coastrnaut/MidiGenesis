# Tasks: Fresh isolated workspace per study cell (MG-1764)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: requested by the acceptance (one planted CTest, `backlog.cap_0290.ac01_apply_fresh_isolated_workspace_study`).

## Phase 1: Setup

- [X] T001 Read the kit run loop (tools/evidence/kit/run/run.cpp), replay (tools/evidence/kit/records/replay.cpp), the operation context (tools/evidence/kit/ops/registry.h) and the planted-operation test pattern (registerTestOperation users under tests/evidence/kit/) to fix where the cell folder is made and removed

## Phase 2: Foundational

- [X] T002 Add `cacheDir` to the operation context in tools/evidence/kit/ops/registry.h and a shared helper `freshCellWorkspace(root, cellId)` (remove leftover `work/<cell id>/`, create it and `cache/`; failure → `evidence.kit.cell_workspace`) plus `workspaceListingSha256(dir)` (lines `<relative path>\t<dir|bytes>\t<sha256 or ->`, paths relative to the cell folder with `/` separators, byte order, LF-terminated) in tools/evidence/kit/run/run.h and run.cpp

## Phase 3: User Story 1 (P1) — every cell starts clean and says so

**Independent test**: the run part of the acceptance script (three cells, resume with a leftover folder).

- [X] T003 [US1] In tools/evidence/kit/run/run.cpp use the helper for each cell that enters its operation; write `workspace` (`work/<cell id>`), `cache` (`work/<cell id>/cache`) and `workspace_listing_sha256` on the `started` line before the operation; set `workDir`/`cacheDir`; remove the folder after the cell; a cell whose folder cannot be made is recorded failed with `evidence.kit.cell_workspace` and its operation does not run
- [X] T004 [US1] Create the test program tests/evidence/g005/g005_main.cpp (`mg_evidence_g005`: runs `mgevidence::runCli` with a test-only operation `cell_peek/1` registered through registerTestOperation that writes a candidate file into its workspace and cache and records in its output what it found in both folders at start)

## Phase 4: User Story 2 (P1) — a replay refuses another cell's receipt

**Independent test**: the replay part of the acceptance script (borrowed receipt, wrong sequence).

- [X] T005 [US2] In tools/evidence/kit/records/replay.cpp check each receipt fed to a cell: document `attempt_id` must equal the cell id (`refused: receipt of another cell <file>`) and `seq` the cited sequence (`refused: receipt sequence <file>`); the operation does not run, `refused_receipts` counts it, exit 0; replayed cells get a fresh `work/<cell id>/` with `cache/` under the replay output, removed afterwards
- [X] T006 [US2] Write tests/evidence/g005/cells.cmake (planted definition tests/evidence/g005/peek-def.json with three cells of `cell_peek`/mock transport; checks: 3 of 3 started lines carry their own folder, cache and the empty-folder listing hash; no cell sees an earlier candidate; work/ empty after the run; a planted leftover folder before `--resume` gives the empty-folder hash; replay part on a mock run of two transport-using `mock_reply` cells (planted definition tests/evidence/g005/mock-two.json, two seeds): unchanged replay all `equal`, `refused_receipts` 0; journal of cell B citing cell A's receipt (with its correct checksum) → B `refused: receipt of another cell`, B's operation not run; a receipt whose recorded `attempt_id` names no plan cell (checksum updated) → refused the same way; a receipt with a changed `seq` → `refused: receipt sequence`; real sends 0) and register `backlog.cap_0290.ac01_apply_fresh_isolated_workspace_study` (label evidence, TIMEOUT 300) with the `mg_evidence_g005` target in tests/evidence/CMakeLists.txt

## Phase 5: Polish

- [X] T007 Build through the build token (targets mg_evidence mg_evidence_g005) and run `ctest -R "^backlog[.]cap_0290[.]ac01_apply_fresh_isolated_workspace_study$|^evidence[.]kit"` in build/windows-msvc-ninja/Release; existing kit run/replay tests unchanged

## Dependencies

Setup → Foundational → US1 → US2 → Polish. US2 reuses the helper of T002 and the test program of T004.

## Parallel opportunities

T003 and T005 touch different files after T002.

## Implementation strategy

MVP = US1; US2 completes the acceptance. Commit after each phase.

Implementation note: `kit plan` requires 2-16 arms, so the planted definitions carry two arms: peek-def.json has three
cell_peek cells beside three mock_reply cells (every started line is checked), and mock-two.json has two mock_reply arms on one
seed (cells A and B).
