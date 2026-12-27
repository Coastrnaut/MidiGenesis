# Outside converge: MG-4396
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
Skill result: converged
This replaces the author's earlier converge.md; that one stays in Git history.

Read only, no build or run. Entry point: the studio window builds the Provider studio (src/gui/mainwindow.cpp:680) and the Models page
(ModelManager, src/gui/panels.cpp:524). Tests: `backlog.mg_4396.<case>` (labels tier_gate; tests/qt/CMakeLists.txt:2042-2054 → tests/gui/test_mg4396_typed_limits.cpp,
the whole studio window offscreen), all seven Passed in gate 2.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | Provider studio limits built at provider_studio.cpp:249-253, storeWhenTyped :256-257 (keyboard tracking off, src/gui/typed_limit.h:24-28) → valueChanged → setBudget :385-387; Models page panels.cpp:695 storeWhenTyped → :703 setLimits | yes | cost_typed_key_by_key, every_field_waits (tier_gate) | Passed | field tips "Session cost limit (0 = unlimited)" (provider_studio.cpp:253) | not asserted (labels unchanged by this id) | - |
| FR-002 | TypingGoesOn filter swallows FocusOut for ActiveWindow / Popup reasons (typed_limit.h:11-21) | yes | cost_typed_key_by_key (Enter, Tab, other field), other_window_does_not_end_cost | Passed | - | - | - |
| FR-003 | takeTypedLimits (provider_studio.cpp:1111-1113) before "Use these limits" (confirmLimits :1115-1116, button :264), Check status (:1210-1211), batch buttons (:356-363) | yes | button_takes_typed_limit (Use these limits, checkStatus, studioBatchOffer) | Passed | button "Use these limits" | button_takes_typed_limit clicks it by object name | - |
| FR-004 | a request is judged by the stored prefs; the field reports no value while typing (FR-001 chain) | yes | request_while_typing_uses_stored_cost (compose while typing: no request) | Passed | - | - | - |
| FR-005 | emptied field: no finished number, stored limit shown again | yes | empty_field_keeps_limit | Passed | - | - | - |
| FR-006 | steps still emit valueChanged at once with tracking off (Qt spin box) | yes | step_is_stored_at_once | Passed | - | - | - |
| FR-007 | list of all limit fields with how each is read: research.md:18-37; every other field is read at its button (spot check: run_policy_panel.cpp:150, role_config_panel.cpp:154-155, variant_generation_panel.cpp:276 only update previews) | yes | every_field_waits (all spin boxes of the Provider studio and the Models page, test :126-147) | Passed | - | - | - |
| SC-001 | as FR-001 | yes | cost_typed_key_by_key | Passed | - | - | - |
| SC-002 | as FR-001 (6 fields) | yes | every_field_waits | Passed | - | - | - |
| SC-003 | as FR-001, FR-007 | yes | every_field_waits | Passed | - | - | - |
| SC-004 | planted faults (T013: 6 of 6 caught, logs outside the repo) | n/a (process: planted-fault check, outside the gate) | - | - | - | - | - |

## Gaps
None. Notes: code tasks T002, T005, T007, T009 are unticked although the code is in place (typed_limit.h, provider_studio.cpp:256-257, :1111, panels.cpp:695);
T010's sentence is present (docs/guides/ai-composer.md:968).
