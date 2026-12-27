# Outside converge: MG-4152

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b); replaces the author's converge by reading at 337b148677 (in Git history)
- outcome converged (0 gaps)

Chain: `midigenesis_ws studio edit apply --ops F --input S` -> addEditCommands registered (src/cli/studio/studio_commands.cpp:252)
-> addEditCommands (src/cli/studio/studio_edit.cpp:680) -> cmdEditApply (:329) -> applyOpWithReport per op (:352) ->
applyOpWithReport (:257-271): place or pitch change counts (:264), gen::motif::leftKeyWarning (:266), "moving puts" for a
move op (:267-268), warning appended, the op already applied (:260), ok returned (:270).
Tests: mg4152.moved_note (tests/cli/studio/edit/test_mg4152_moved_note.cpp through wscli::run, the real command line in
process, :62) and backlog.r8_006.ac01 (MG-2279, test_mg2279_left_key.cpp): both tier_gate, Passed in join-r1-product.log.

| Item | (a) caller from entry point | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 move/transpose checked when place changes | chain above, :264 | mg4152.moved_note (:95-101 F4 moved one bar, one warning); tier_gate; Passed | "op 1: moving puts 1 note out of the key: F4, first at bar 2, outside G major" | yes, checked exactly (:100) |
| FR-002 "moving puts" vs "transposing moves" | :267-268 | mg4152.moved_note (:100, :106); backlog.r8_006.ac01 (:127 transpose text); tier_gate; Passed | both texts | yes (:100, :127) |
| FR-003 notes written, never refused | :260, :270 | mg4152.moved_note (:101 one modified note, exit 0); tier_gate; Passed | n/a | no |
| SC-001 1 warning planted, 0 inside C major | as FR-001 | mg4152.moved_note (:98, :110-116); tier_gate; Passed; the pitch-only plant turned it red (tasks.md T004, g7-plants.tsv) | as FR-001 | no |
| SC-002 MG-2279 test unchanged | as FR-002 | backlog.r8_006.ac01; tier_gate; Passed | as FR-002 | no |

T005 (Phase 3, open: "run from the q-try drop") is met by the gate run above; no box ticked here.
