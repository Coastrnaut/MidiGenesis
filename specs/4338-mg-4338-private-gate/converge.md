# Converge: MG-4338 one gate before each send

Read at af83ffc220, stage 1. **Nothing is built and no test has run**: the files pass the compiler's syntax check, one by one. So no row says "passed";
a row says where the code and the test that will show it are, or names the gap. The patches of the planted faults are
`C:/GIT/MidiGenesis-tmp/spec-handover/planted-4303-*.patch` (MG-4303, contracts/route-tests.md).

| Item | Code | Test | State |
|---|---|---|---|
| FR-001 | include/midigenesis/ai/private_gate.h:21, include/midigenesis/ai/provider.h:92 | `private.gate.rule`, `private.route.unknown` | in the code; not run |
| FR-002, US2/AC2, US2/AC3 | src/ai/provider/provider.cpp:245, src/qt/provider_factory.cpp:376, src/qt/provider_factory.cpp:439 | `private.gate.running`, `private.gate.retry`, `private.route.unknown` | in the code; not run |
| FR-003, US2/AC4 | src/ai/consent/private_gate.cpp:47, src/ai/consent/private_gate.cpp:26 | `private.gate.rule`, `private.gate.other_song` | in the code; not run |
| FR-004, US1/AC1, SC-001 | src/ai/verbs.cpp:597, src/ai/api_verb_route.cpp:242, src/gui/api_verb_transport.cpp:71, src/gui/ai_verb_transport.h:65, src/gui/cli_verb_transport.cpp:45, src/qt/cli_studio_route.cpp:460, src/qt/cli_studio_route.cpp:601, src/gui/ai_song_flow.cpp:176, src/orchestration/llm_song_plan.cpp:849, src/orchestration/contextual_actions.cpp:543, src/gui/ai_connection.cpp:483, src/gui/composer_session.cpp:579, src/orchestration/full_song_workflow.cpp:508, src/orchestration/pairwise_judge.cpp:746, src/cli/studio/studio_critique.cpp:186, src/cli/studio/studio_critique_s5a.cpp:127, src/cli/studio/studio_provider.cpp|privateRefusal(inv, src/ai/factory/factory_run.cpp:311, src/ai/provider/batch_send.cpp:320 | `private.route.r1_ask`, `private.route.r1_edit`, `private.route.r2_cli`, `private.route.r6_region`, `private.route.r7_roles_text`, `private.route.r7_role_tools`, `private.route.r7_window`, `private.route.r8_critique`, `private.route.r9_plan_file` | in the code; not run |
| R3 to R5 from inside a marked song | src/gui/mainwindow.cpp:1986, src/gui/ai_song_flow.cpp:176 | `private.route.r3_create`, `private.route.r4_compose`, `private.route.r5_generate` | in the code; not run |
| US1/AC3 (R10, R11, a new song) | src/gui/provider_studio.cpp:655, src/gui/panels.cpp:1021 | `private.route.r10_batch`, `private.route.r11_check` | in the code; not run. US1/AC3 names "a new song from a sentence": in stage 1 this holds only without an open marked song (MG-4303, Clarifications) |
| FR-005, US3/AC1 | src/ai/provider/provider.cpp:285, src/ai/provider/structured.cpp:497 | `private.gate.no_fallback` | in the code; not run |
| FR-006, US2/AC1 | src/ai/provider/batch_send.cpp:320, src/qt/cli_studio_route.cpp:601 | `private.gate.saved`, `private.gate.retry`, `private.route.r10_batch` | in the code; not run |
| FR-007, US1/AC2, SC-003 | the statement isn't part of the request's text or hash | the unmarked song in each route test; the existing request-text tests | in the code; not run |
| FR-008 | src/ai/consent/private_gate.cpp:26 | canary words in each route test | in the code; not run |
| SC-002 | src/qt/provider_factory.cpp:439 | `private.route.unknown` | in the code; not run |
| SC-004 | patches `gate-*`, `route-r1` to `route-r11` | each patch names its test | written; not applied to a build |

## Gaps

- T013 names `src/qt/factory_cli_route.cpp`: no change was needed, its requests come from `factory_run.cpp`.
- T001 names the case "changed": stage 1 has no such case, any present mark refuses.
- `private.route.r11_check` tests the provider chain with the statement of the check, not the button in the window.
- `private.gate.running` and `private.gate.other_song` have no patch of their own; `planted-4303-gate-saved.patch` (marks read once) is the fault for them.
