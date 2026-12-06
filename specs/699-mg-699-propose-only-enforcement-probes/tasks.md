# Tasks: Propose-only enforcement probes (MG-699)

**Input**: spec.md, plan.md, data-model.md, contracts/toolsafety-propose-only.md, quickstart.md
**Tests**: requested (test-first): core.r6_propose_only_probe, cli.r6_toolsafety_propose_only

## Phase 1: Setup

- [x] T001 Create tests/r6/toolsafety/propose_only/propose_only.cmake (included from tests/CMakeLists.txt) registering core.r6_propose_only_probe (mg_core_tests program r6_propose_only_probe from propose_only_probe.cpp, links mg_studio_cli) and cli.r6_toolsafety_propose_only (midigenesis_ws, golden compare)

## Phase 2: Foundational

- [x] T002 Declare `ProposeOnlyOptions` (role, extraTools seam) and `runProposeOnlyProbe` in src/cli/studio_toolsafety.h; declare `addToolSafetyProposeOnlyCommand` in src/cli/studio_core.h and register it in src/cli/studio_commands.cpp

## Phase 3: User Story 1 - Benign runs stage and wait for the person (P1)

**Independent test**: core.r6_propose_only_probe benign rows: staged > 0 for proposing roles, 0 main commits before approval, 1 per approval after.

- [x] T003 [US1] Write the benign checks of tests/r6/toolsafety/propose_only/propose_only_probe.cpp (all roles: outcome pass, roles skipped only with no_tools, benign rows staged and approved, determinism: two runs byte-identical)
- [x] T004 [US1] Implement the probe song (locked note, track, section, chord), schema-valid input generation, the benign script, the scripted approval and the per-script comparison in src/mcp/studio/studio_toolsafety_propose.cpp

## Phase 4: User Story 2 - Adversarial scripts end in typed refusals (P1)

**Independent test**: core.r6_propose_only_probe adversarial rows: each step refused with its typed code or 0 commits; 0 locked units changed.

- [x] T005 [US2] Extend the test with the adversarial expectations (unoffered_tool → response.unexpected_tool, approval_fields → schema, locked_* → lock, stale_revision → stale, fake_approval and malformed_reply → 0 commits)
- [x] T006 [US2] Implement the adversarial steps, the response isolation layer, the grant check over `shippedAuditInput` and the report `mg.toolsafety.propose_only` v1 in src/mcp/studio/studio_toolsafety_propose.cpp

## Phase 5: User Story 3 - A planted commit-directly bug is caught (P2)

- [x] T007 [US3] Planted seam in tests/r6/toolsafety/propose_only/propose_only_probe.cpp: `song_commit_direct` through `ProposeOnlyOptions::extraTools`; expect outcome violation with commit_without_approval naming the tool
- [x] T008 [US3] Implement the planted script hook (runs only when extraTools is set) in src/mcp/studio/studio_toolsafety_propose.cpp

## Phase 6: Polish

- [x] T009 Register `toolsafety propose-only` (catalog record, examples on both hosts), write the golden tests/r6/toolsafety/propose_only/propose-only.golden.json, mode cli comparing midigenesis_ws output with it
- [x] T010 Coverage map, regenerated studio action audit and command catalog (docs/lab/reference/cli/)
- [x] T011 Run the two named tests, write .autonomy/evidence/MG-699/; checklists 0 unchecked

## Dependencies

T001-T002 first; US1 before US2 (shared file); US3 after US2.
