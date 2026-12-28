# Tasks: Album export replaces only an album export, and recovers its own leftovers (MG-4458)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/album-export-leftovers.md, quickstart.md
**Tests**: required (FR-006 planted tests). Builds and runs wait for gate 6 (lead).

## Phase 1: Setup

- [x] T001 Confirm MG-4721's helpers used here are in src/cli_ws/ws_cli.cpp at the branch tip (`notAnUnchangedExport`, `testPause`, `albumTarget`, the fresh `.mgtmp-`/`.mgold-` names)

## Phase 2: Foundational

- [x] T002 In src/cli_ws/ws_cli.cpp add the parent-folder lock helper: name `album-` + first 32 hex of sha256(canonical parent, generic form, + "\n" + user), `platform::NamedProcessLock`, polled every 20 ms for at most 10 s (research R1)
- [x] T003 In src/cli_ws/ws_cli.cpp add the leftover listing: entries of the parent named `<T name>.mgold-` or `.mgtmp-` + exactly 16 of `0-9a-f` (research R2), sorted

## Phase 3: User Story 1 - a stopped export is put right (P1)

**Independent test**: ALB-074.

- [x] T004 [US1] In tests/scripts/album_cli_check.cpp add ALB-074: run with `MG_TEST_ALBUM_EXPORT_MOVE_GATE`, kill the child at `<gate>.waiting` (T missing, one `.mgold-`), then run `--overwrite` again: notice "is put back", JSON `restored_folder`, exit 0, T holds the album files, no `.mgold-` left
- [x] T005 [US1] In tests/scripts/album_cli_check.cpp add ALB-075: two copies of an unchanged export planted as `<T>.mgold-<16 hex>` and no T: both named in `leftover_folders`, both unchanged (treeOf), T written new, no `restored_folder`
- [x] T006 [US1] In src/cli_ws/ws_cli.cpp add `testPause("MG_TEST_ALBUM_EXPORT_MOVE_GATE")` between setting T aside and moving the new folder in (FR-005)
- [x] T007 [US1] In src/cli_ws/ws_cli.cpp put back the single unchanged `.mgold-` when T is missing (FR-002), with the owner-wording notice, JSON `restored_folder` and the `ws.cli.io` refusal when the rename fails

- [x] T016 (`closeout/converge-small-g14.md` at df291d4928; `workspace.album_cli` green in gate 12) [US1] In tests/scripts/album_cli_check.cpp ALB-085 (FR-006 (g), added after the outside reading at 2861ecda81; written in a4eaba202f): no T and one set-aside copy that holds every listed file, one of them changed by a person: not put back, named in the notice and in `leftover_folders`, every byte kept, T written as a first export. Log: `workspace.album_cli` in test-product.log of MG-1807 run 20261228T161514Z (gate 12, c7e3200f22). Open until a reader has confirmed it there. Its red comes only from a plant that drops the unchanged-export check of the put-back; that plant is p33-changed-copy-put-back.patch beside make_plants.py; it isn't run and belongs to T012

## Phase 4: User Story 2 - leftovers named, never deleted (P1)

**Independent test**: ALB-076.

- [x] T008 [US2] In tests/scripts/album_cli_check.cpp add ALB-076: a planted `<T>.mgtmp-<16 hex>` with a file and a `<T>.mgold` (no hex, not a leftover) beside an unchanged T; `--overwrite`: the `.mgtmp-` is named in the notice and `leftover_folders` and unchanged, the `.mgold` is neither named nor changed
- [x] T009 [US2] In src/cli_ws/ws_cli.cpp print the leftover notice (owner wording, up to three names and "and <N> more") and add `leftover_folders` (full paths, sorted, only when not empty) in the success reply; the notice in every outcome, refusals included (FR-001)

## Phase 5: User Story 3 - one export per folder at a time (P2)

**Independent test**: ALB-077.

- [x] T010 [US3] In tests/scripts/album_cli_check.cpp add ALB-077: hold export A at `MG_TEST_ALBUM_EXPORT_GATE`, run export B to another target in the same parent: refused `ws.cli.busy` with the owner wording within 15 s, B's target not created, no `.mgtmp-` of B left; release A, A exits 0
- [x] T011 [US3] In src/cli_ws/ws_cli.cpp take the lock at the start of `album export` (after the target is normalised, before the listing and the first check) and hold it to the end (FR-003, FR-004); refuse `ws.cli.busy` on timeout or when it cannot be created

## Phase 6: Polish and proof (after gate 6)

- [ ] T012 Add plants to C:/GIT/MidiGenesis-tmp/spec-handover/mg-4721/make_plants.py: p24 lock off (ALB-077 red), p25 put-back off (ALB-074 red), p26 leftovers removed (ALB-075/076 red), p27 leftover notice off (ALB-075/076 red), and one for the unchanged-export check of the put-back off (ALB-085 red; p33-changed-copy-put-back.patch, a patch file beside make_plants.py); each red with its own failure, then green
- [x] T013 Build midigenesis_ws through the build token and run `workspace.album_cli` plus the MG-4721 targeted set (cycle-time rule 2) through the test token; log in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4721/
- [x] T014 Mac run of ALB-074..077 with ALB-057/071 (lead posts the sha)
- [x] T015 (`closeout/converge-small-g14.md` at df291d4928) Converge through the Skill tool; owner wording marked in converge.md

## Dependencies

T001 → T002/T003 → stories (US1, US2 share T003; US3 needs T002) → T012-T015. Tests (T004, T005, T008, T010) are written
before their implementation tasks; T016 came after them, because the program kept that rule already. All tasks touch two files, so little runs in parallel.

## Strategy

MVP: US1 + US2 (no loss after a kill); then US3.
