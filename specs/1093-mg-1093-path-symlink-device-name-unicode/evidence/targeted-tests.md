# Targeted tests: MG-1093 (slot-8, agent-ninja-release, Windows x64, 2026-12-10)

Cycle-time rule 2 targeted run; the batch gate is the full run.

## Feature tests (`^core\.r8_reliability_paths_`, with the MG-1092 cases and map checks)

6 of 6 path cases passed (20 of 20 in the joint run): paths_contain (27 rows), paths_links (outside, inside, chain,
dangling; symbolic links were permitted, so nothing was skipped; one FINDING dangling_inside), paths_root (MCP listing
{"song.mgl"}, `..` spelling equal, relative/UNC/drive-root/missing roots refused with mcp.workspace.bad_root),
paths_device_names (81 rows; FINDING lines export/import/shared_rule), paths_unicode (9 names), paths_unicode_cut
(7 long names; FINDING unicode_cut in 4). Every created path lies under `<build>/test-temp/<test>` and is removed on
success. governance.r8_fault_map passes with F40-17/F40-18 and R8F40-AC04 required.

## Area and governance tests

Same 455-test run as MG-1092 (see specs/1092-mg-1092-fault-map-reliability-tests/evidence/targeted-tests.md): no
failure lies in tests/reliability or the fault map; the 25 failures are the brief's known list, the build-provenance
tests of a partly rebuilt slot, and three load-sensitive tests that pass alone.
