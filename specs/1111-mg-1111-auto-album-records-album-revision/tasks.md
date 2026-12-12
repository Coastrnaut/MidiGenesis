# Tasks: Auto album records an album revision (MG-1111)

**Input**: specs/1111-mg-1111-auto-album-records-album-revision/ (spec.md, plan.md, research.md, data-model.md,
contracts/auto-album-saves-album.md, quickstart.md)

**Tests**: requested by the spec (SC-001..SC-004); written before the code change.

## Phase 1: Setup

- [X] T001 Build the slot Release (token wrapper, agent-ninja-release) and record the baseline of `^(core\.r6_auto_album_(loop|locality)|cli\.r6_auto_album|cli\.r6_studio_c57_e32_routes|research\.r6_e32|research\.r7_equiv_e32)$` in specs/1111-mg-1111-auto-album-records-album-revision/tasks.md notes

## Phase 2: User Story 1 - the album an auto album run made is the workspace album (P1)

**Goal**: FR-001..FR-005, FR-007. **Independent test**: `cli.auto_album_saves_album`.

- [X] T002 [US1] Write tests/cli/studio/auto_album/auto_album_saves_album.cmake (cmake -P, midigenesis_ws only, offline/mock): clean-4 on a fresh project: exit 0, `result.album.number` 1, `result.album.revision` matches `a1-<64 hex>`; `studio album duplicates --project P --json` exit 0 with `result.album` naming the same token and 4 tracks whose `branch` equals the id of each `track_branches[i]` (ids from `studio branches` / branch list command); `album check` exit 0; a second auto album run on the same project gives `album.number` 2 (append-only on top of the head); seam-1-2 scripted run: album track t2 names the id of `auto-album/run-1/t2/p1`; main head unchanged; prints `auto_album_saves_album: OK`
- [X] T003 [US1] Register `cli.auto_album_saves_album` in tests/cli/CMakeLists.txt beside cli.r6_auto_album (same WS/FIXTURES/ROOT/WORK arguments, PASS_REGULAR_EXPRESSION `auto_album_saves_album: OK`, TIMEOUT 900, Qt PATH environment); reconfigure; run it and see it fail before T005
- [X] T004 [P] [US1] Extend tests/r6/autonomy/album/auto_album_loop_check.cpp: clean-4 run has `album` with number 1 and the stored head (ws::AlbumService) names, per track, the branch id of `track_branches[i]`; the stop record's evaluation has `album`; record count stays 7; the rerun toJson equality holds; the empty-album case has no `album` and no stored album
- [X] T005 [US1] In include/midigenesis/composer/autonomous_album.h add `std::optional<std::pair<std::string, std::uint64_t>>`-style `album` member (token, number) to AlbumRun and update the header comment (owner 2026-12-10 "Auto album saves an album": the run stores its album; still never promotes or changes main); in src/composer/autonomous_album.cpp, inside `finish` when n > 0 and before the `album_stop` record: map `track_branches` names to branch ids through `song_->branches()`, copy `o.album` with each track's `branch` set, commit through `ws::AlbumService(*song_).commit(album, headToken or "", "studio auto album run N", ws::Actor::user())`, store token and number; `toJson` writes `album: {revision, number}` only when set
- [X] T006 [US1] Document `album` in kAlbumOutput of src/cli/studio/studio_auto.cpp (object with `revision` string and `number` integer >= 1; not required)

## Phase 3: User Story 2 - the E32 step list records the album step (P2)

**Goal**: FR-006. **Independent test**: research.r6_e32 block E32-070..072, research.r7_equiv_e32.

- [X] T007 [US2] Add block `albumStepBlock` to tests/r6/e32/test_e32.cpp: build the part-2 case, plant after each `auto_album` call followed by its `<unit>|duplicates` call an `album` call for `<unit>|album` (a new recorded call file with an `album check` envelope, listing relisted); E32-070 the result equals the unplanted run's result; E32-071 one planted album call refused (exit 7) adds exactly one exclusion `<unit>|album` and leaves the grade equal; E32-072 an album call placed before its `auto_album` is refused `entry.validation.steps`
- [X] T008 [US2] In tools/evidence/entries/e32.cpp `part2()`: after a successful `auto_album`, when the next recorded call is unit `<unit>|album` step `album`, consume it with `call()`; then `duplicates` as before; update the header comment
- [X] T009 [US2] In scripts/experiments/e32/analysis.py part 2: after a successful `auto album`, `call(ctx, steps, unit + "|album", "album", ["album", "check", "--project", str(project)])`, then duplicates; keep the file within 50-120 lines and update its docstring step 4
- [X] T010 [US2] Teach the simulators: tests/r6/e32/test_e32.py and tests/r6/e32/test_e32_entry.py answer `album check` (exit 0, `{"outcome": "pass"}`); test_e32_entry.py compares the oracle argv with the new argv minus `album check` calls (the oracle predates the step), stating why

## Phase 4: Polish

- [X] T011 Build; run the T001 regex plus `cli\.r6_auto_album_saves_album`, the album CLI suites `^cli\.(r6_album|album|r6_auto).*`, `^evidence\.` and `^(governance|docs)\.` through the test token; record totals below
- [X] T012 Tick tasks, commit `MG-1111 implement: ...`

## Dependencies

T001 -> T002/T003/T004 (tests first) -> T005 -> T006; T007 -> T008; T009 -> T010; T011 after all.
Parallel: T004 and T007 (different files) while the build runs; US2 does not depend on US1 code.

## Implementation Strategy

MVP = US1 (the album is stored and read). US2 adds the evidence step.

## Notes
- T001 baseline 2026-12-11: the regex suites passed on the slot before the change (core.r6_auto_album_loop/locality,
  cli.r6_auto_album, cli.r6_studio_c57_e32_routes; research.r6_e32 and research.r7_equiv_e32 are extended tier,
  run with agent-ninja-tier-extended).
- Implement findings: (1) the album revision token hashes the per-workspace track branch ids, so the `album_stop`
  record keeps `album.number` only (spec Clarifications, FR-002); the core rerun comparison drops the token.
  (2) E32-070 plants 24 album steps (one per successful recorded `auto_album` unit). (3) The equivalence test lists
  `album check` among the follow-on calls (D). (4) The CLI test lives in tests/cli/studio/auto_album/ as
  cli.auto_album_saves_album (no new round wording; governance.no_round_wording ratchet) with a tests/test-audit.tsv row.
- T011 results 2026-12-12: feature and area suites 10/10 and 12/12; research.r6_e32 and research.r7_equiv_e32 pass
  (extended tier); governance/docs: failures only in generated files left to the lead's regen (catalog docs, CLI
  reference, studio.py client block: r6_studio_catalog_docs, r6_studio_cli_reference, r6_cli_reference_complete,
  r6_studio_client_catalog, r6_test_honesty's client-catalog case) and the pre-existing EBR-007 waiver
  (governance.r6_evidence_build_record, other commits' build inputs).
