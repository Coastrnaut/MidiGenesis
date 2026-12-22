# MG-1873 run evidence (slot 6, 2026-12-22, at e963a3f199)

Command `mg_evidence kit base-check --brief FILE` (schema mg.kit.base_check/1, seed 0).
Test evidence.kit_base_check: passed. Planted briefs caught: compile_failed, scope_bar_empty (rest_bar.json: the line
rests through bar 4), scope_notes_below_minimum, locked_notes_below_minimum, lock_check_vacuous (with
locked_notes_below_minimum), scope_check_vacuous; refusals exit 7: no plan, ghost lock track, ghost scope track, to_bar
past the song, bars out of order; seeds 7 and 99 byte-identical; nothing written to the working folder.
Deviation from T005 wording: the test checks exit status only (no PASS_REGULAR_EXPRESSION), so no honesty entry is
needed. governance.interface_index and governance.r6_test_honesty passed with the command in place (no regeneration).
Shared files: tools/evidence/CMakeLists.txt, tools/evidence/kit/kit_commands.cpp, tools/evidence/kit/ops/scoped/scoped.h,
tests/evidence/CMakeLists.txt.
