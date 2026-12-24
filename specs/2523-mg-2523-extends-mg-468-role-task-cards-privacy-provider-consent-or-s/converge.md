# Outside converge: MG-2523 (role task cards name the provider profile, extends MG-468)

Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-04 (outside converge, decision 446 A3, 5b)
Outcome: converged · Gaps: 0

Entry point (studio window action): View > Roles > Task cards, `actionShowRoleTaskCards`
src/gui/studio_shell.cpp:1945 -> openRoleView src/gui/studio_shell.cpp:1942 (`roleViews_->showView("cards")`); the live
profile source is wired at src/gui/studio_shell.cpp:1096-1097 -> src/gui/role_views_host.cpp:64, :121 ->
src/gui/role_task_cards_panel.cpp:82 (setProfileSource) -> refresh :87, :116 (profiles read at refresh) -> card build
src/orchestration/roles/role_task_cards.cpp:138 -> nameProvider :46 -> profileDisplayName :61.
Call chain below = "chain" for short.

Tests: A = backlog.r8_250.ac01 (tests/core_standalone/task_card_profile_name_check.cpp; tier_gate; Passed);
G = test_role_task_cards_panel (tests/gui/test_role_task_cards_panel.cpp; tier_gate; Passed).

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 label + kind + model + id | chain; role_task_cards.cpp:54-56 | A; G | "<label> (<kind>, model <m>), profile <id>"; checked by A and G | none |
| FR-002 empty label name | chain; role_task_cards.cpp:35, :62 | A | "Claude API, model <m>" / "OpenAI-compatible server, model <m>"; checked by A | none |
| FR-003 not configured | chain; role_task_cards.cpp:49-52 | A; G (test line 75) | "profile <id> is not configured on this computer"; checked by A and G | none |
| FR-004 offline text kept | chain; role_task_cards.cpp:47, :137 | A | "offline (native algorithms)"; checked by A | none |
| FR-005 secret-like label hidden | chain; role_task_cards.cpp:62 (ai::redactText) | A (planted sk-ant- key, test line 67) | FR-002 name instead; checked by A | none |
| FR-006 60-character cut | chain; role_task_cards.cpp:39-44, :63 | A (test line 57) | first 60 characters + "..."; checked by A | none |
| FR-007 no registry = MG-468 text, nothing written | other callers use the defaulted null argument (role_task_cards.cpp:138 guard) | A (Q4 sub-case) | MG-468 card text; checked by A | none |
| FR-008 planted reversion fails ac01 | n/a (test property) | A | n/a | none |
| FR-009 planted profiles, no provider call | n/a | A; G | n/a | none |
| FR-010 assigned profile named; provenance kept; two optional fields | chain; role_task_cards.cpp:48, :54; provenance :186-187 unchanged | A | as FR-001 | none |
| FR-011 screen names cards from profiles at refresh | studio_shell.cpp:1097 -> role_task_cards_panel.cpp:116 | G | named card, "not configured" before the profile exists; checked by G | none |
| SC-001 labelled profiles show the label | chain | A; G | as FR-001 | none |
| SC-002 zero secret-like labels | chain | A | as FR-005 | none |
| SC-003 without profiles = MG-468 output | defaulted argument | A | as FR-007 | none |

No gaps. tasks.md unchanged.
