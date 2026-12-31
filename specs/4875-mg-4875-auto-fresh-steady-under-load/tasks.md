# Tasks: auto fresh end-to-end test steady under load (MG-4875)

**Input**: spec.md, plan.md, research.md, quickstart.md. Test-only.

## Phase 1: User Story 1 - the guard does not fail by chance (P1)

- [x] T001 [US1] In tests/cli/group4/auto_fresh_end_to_end.cmake extend the KILL step: points 1..12 then up to 40 more at changes 3-6, a stored-run count before each extra start, stop when stored runs outnumber finished starts, kill folders `kill-<start number>`, `_n_points` = starts made (FR-001, FR-002); final checks unchanged (FR-003); header comment updated. Done in 33adca8013 (diff read: 25 lines added, 4 changed, only this file)
- [x] T002 [US1] After gate 6: build `midigenesis_studio` through the build token, then run `ctest --preset agent-ninja-release -R "^cli\.group4\.auto_fresh_end_to_end$" --repeat until-fail:20 -j 8 --timeout 900` through the test token; log in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4875/ (SC-001, SC-002) (log: spec-handover/mg-4875/repeat20.log at 09f47da305, 20 of 20 green)
- [x] T003 [US1] Gate 7: the test passes in the product guard tier (lead's gate log) (ticked 2026-12-26 from the log: cli.group4.auto_fresh_end_to_end "Passed" in gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test #3480 of test-product.log; the change joined at gate 8, not gate 7; confirmed by the outside closeout read of 2026-12-26, section B)

## Phase 2: Polish

- [x] T004 (2026-12-30: speckit-converge run on b40115a3d4, no finding, no task added; see converge.md) (a text; ticked under the owner's answer of 12-30 21:08, C:/GIT/MidiGenesis-tmp/closeout/owner-answers-gate-17.txt; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-g22-c.md, sha256 e1ab6dd818, read at 4fe4030628; since then only the watcher in tests/cli/kill_at_write.cmake changed, and with it cli.group4.auto_fresh_end_to_end no. 4381 Passed at the first try in gate 32, run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4) Converge through the Skill tool after T002

## Dependencies

T001 → T002 → T003; T004 after T002.
