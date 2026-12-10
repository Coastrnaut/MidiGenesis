# Analyze report: MG-1013 (recorded per PM process 2026-12-09)

Run of /speckit-analyze on spec.md, plan.md, tasks.md and contracts/build-options.md after /speckit-tasks.

| ID | Category | Severity | Location | Finding | Disposition |
|---|---|---|---|---|---|
| C1 | Coverage | HIGH | spec FR-003 vs tasks T016 | FR-003 requires identical per-target compile and link options, but T016 compared only the target list | Fixed: T016 compares target names and, for every non-oracle target, compile fragments, defines and link fragments from the file API, base commit vs head |
| U1 | Underspecification | LOW | tasks T008, contract FULL=ON | The tools' "usage or self check" command is not named per tool | Accepted: T008 picks each tool's documented no-argument/usage form at implement time and records it in the log; exit 0 required. Implement note: mg_ledger has no --help and answers with its usage line and its documented usage exit code 2, which the check requires for that tool (mg_evidence --help exits 0) |
| U2 | Underspecification | LOW | contract build.core_only | About six configures in one test (two dirs, research off, two refusals, docs absent) | Accepted: configure-only with tests off; TIMEOUT 900 in T002; no shared files, so no RUN_SERIAL |
| I1 | Inconsistency | LOW | plan Summary 5 vs allocation draft | The allocation lists cmake/MidiGenesisCompilerCache.cmake, the plan leaves it unchanged | Accepted: no change is needed; stated in plan Summary 5 |
| D1 | Dependency | MEDIUM | spec FR-005a | AC01 "docs absent" is only fully met after MG-1018 moves tokens and icons | Accepted and disclosed: pending list with owner MG-1018; the check prints each pending read |
| K1 | Constitution | none | all | I (default ON; product flags untouched), III (no product link to tools, G1), V (checks first), VI (SKIPPED never pass) | No issue |

Coverage: FR-001/002/004 T003-T005; FR-003 T016; FR-005/005c T006; FR-005a T007; FR-005b T008, T014; FR-006 T010-T011;
FR-007 T009; FR-008/009 T012; FR-010 T013; FR-011 all scripts (WORK only); FR-012 T014-T016.

Metrics: requirements 15 (FR-001..012 with 005a/b/c), tasks 16, coverage 100%, ambiguities 0 open, duplications 0,
critical 0.

Next action: /speckit-implement (MG-1006 reported done by the lead 2026-12-09).
