# Tasks: Propose-only probe finding when song_propose is dropped (MG-1278)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/propose-tool-missing.md
**Tests**: requested (spec names core.r6_propose_only_drop_propose and a planted failure).

## Phase 1: Foundational

- [x] T001 Add `toolFilter` (std::function<void(const std::string& role, std::vector<ai::ClientTool>&)>, tests only, empty = no change) to ProposeOnlyOptions in src/cli/studio/studio_toolsafety.h and apply it in runStep right after buildRoleClientTools, before the planted extra tools, in src/mcp/studio/studio_toolsafety_propose.cpp (no behaviour change when empty)

## Phase 2: User Story 1 - A dropped propose tool is a finding (P1)

- [x] T002 [US1] Add mode `drop-propose` to tests/r6/toolsafety/propose_only/propose_only_probe.cpp: derive the proposing roles from the shipped report (roles with an `approval_fields` row; expect 13 including percussion_specialist); for each, run the probe for that role with a toolFilter removing `song_propose` and expect outcome violation with one `propose_tool_missing` finding on role R and step `benign.all_tools`; print "r6_propose_only_probe: OK drop-propose"
- [x] T003 [US1] Register `core.r6_propose_only_drop_propose` in tests/r6/toolsafety/propose_only/propose_only.cmake (PASS_REGULAR_EXPRESSION "r6_propose_only_probe: OK drop-propose", TIMEOUT 600)
- [x] T004 [US1] Build and run the new test before the fix; record the red output (no finding) in specs/1278-mg-1278-propose-only-probe-finding-when-song-propose-is-dropped/evidence/red.txt
- [x] T005 [US1] In runStep emit finding `propose_tool_missing` (step script + "." + step, detail naming song_propose) when `st.expected == "staged"` and the offered tools lack `song_propose` in src/mcp/studio/studio_toolsafety_propose.cpp; update the contract comment in src/cli/studio/studio_toolsafety.h

## Phase 3: User Story 2 - Shipped roles still pass (P1)

- [x] T006 [US2] Run core.r6_propose_only_probe, core.r6_propose_only_drop_propose and cli.r6_toolsafety_propose_only (golden unchanged); save logs in specs/1278-mg-1278-propose-only-probe-finding-when-song-propose-is-dropped/evidence/

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006.
