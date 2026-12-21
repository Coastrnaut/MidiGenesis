State (branch feat/g-checks-2, covers MG-3473, 3083, 3113, 3128; integ/w1-batch-h is merged): first test run 22 of 23 passed.
core.lock_metre_sustain failed: the test expected the wrong refusal code for deleting a note that has its own lock (the
product did refuse it). The test is corrected but not yet built or rerun. No planted fault has been run.

Next, for the four ids together (step 2's build first without the plants, to rerun core.lock_metre_sustain):
1. Test: `^(core\.lock_metre_sustain|core\.regen_scope.*|cli\.seam_table_section_ends|c.*\.r7_seam_table.*|core\.r6_studio_catalog.*|cli\.control_change_same_seed|gui\.finding_opens_in_roll|gui\.critique\.finding_audition.*|backlog\.cap_0570\..*|governance\.(gate_core_step.*|r6_studio_c.*|interface_index|r6_test_honesty))$`
2. Plant these faults (one build), record the failing lines in each folder's evidence/results.md, remove, rebuild, rerun:
   - 3473: src/generators/edit.cpp, before `t.notes = std::move(kept);`: cut every kept note that crosses tick 7680.
   - 3083: src/analysis/seam_table.cpp: `row["cadence"] = sub;`
   - 3113: src/gui/studio_shell.cpp, showPlace: leave out `viewHistory_.visit(shownPlace());`
   - 3128: src/mgl/compiler.cpp: `if (false && cell.density)`
3. Tick the tasks, converge each id, delete this file, run the cli, mcp and studio suites.
