# Converge draft (writer): MG-1507 (first look by the group-6 build agent)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): tasks_appended (T018 code plants). No product gap found by reading. Open from before: T009, T017 (runs) and
T015: the ten hashes are in tests/unit/test_mutation_recorded_songs.cpp:35-44, recorded by commit 0e40aca48d
(2026-12-14) "at c1d3f0447" per its message; the box stays open because no log of that run was seen here.

| Item | Entry point, input -> visible result | Stored | Code | Test (Qt unit tests, globbed by tests/qt/CMakeLists.txt:17; gate tier) |
|---|---|---|---|---|
| FR-001..003, SC-001 metre | MCP `evolve.mutate` (evolution_tools.cpp:775, :1131) on a 6/8 song with "accent beats" / "syncopate" / "swing" -> preview with accents on eighths 1 and 4 | nothing (read-only preview) | mutation_catalog.cpp:88-95, :463 | test_mutation_meter_key; plant planted-1507-compound-beat.patch |
| FR-004, FR-005, SC-002 key in force | same tool on a song with a key change | nothing | mutation_catalog.cpp:75-84, :133-579 (keyAt at each note) | test_mutation_meter_key; plant planted-1507-first-key.patch |
| FR-006, FR-013, SC-003 same as before | | | | test_mutation_recorded_songs (ten recorded hashes; an empty hash fails) |
| FR-007 versions | `evolve.catalog` lists versions | | mutation_catalog.cpp:937 V2 | test_mutation_catalog |
| FR-010, FR-011 catalog version recorded and refused | MCP `evolve.refine_keep` with another or no `operators_version` -> `mcp.evolve.operators_version`, "Nothing was stored"; staged campaign resume -> `campaign.operators_version` | refinement request and staged checkpoint carry the version | evolution_tools.cpp:983-989, :1196; staged_campaign.cpp:593-600; mutation_catalog.h:20 | test_mcp_evolution, test_staged_campaign |
| amendment 001 outputs name the set | `studio lab qd`, `critique-loop --mode a1`, `critic-ablation`, `arm` | output and manifest | lab_commands.cpp:286, :779, :800, :876; comparative_benchmark.cpp:788-1093 | lab tests named in amendments/001.md |
| FR-008, FR-012 page | docs/lab/reference/evolution/mutation-catalog.md | | | read |
| FR-009 locks, order, codes | | | | test_mutation_catalog |

Kill-and-restart (brief 3b): a staged campaign resumed with another operator set is refused before anything runs; nothing is sent (no provider).
