# Converge: MG-4396 (a typed limit is stored when the typing is finished)

Assessed on the code of 23471445e9. "Case" names the test (`backlog.mg_4396.<name>`); whether it passed stands beside T011 to T013 in
[tasks.md](tasks.md). page = src/gui/provider_studio.cpp, models = src/gui/panels.cpp, helper = src/gui/typed_limit.h.

| Item | Code | Case | Gap |
|---|---|---|---|
| FR-001 six fields store only a finished number | helper:25, page:250-251, models:686 | cost_typed_key_by_key, every_field_waits | none |
| FR-002 what finishes the typing | helper:19 (another window or list does not) | cost_typed_key_by_key (Enter, Tab, click), other_window_does_not_end_cost | the change of window is a sent event, not a real second program |
| FR-003 the buttons take the typed number first | page:1092, :1097, :1194, :351 | button_takes_typed_limit | none |
| FR-004 no request is judged by a passing number | follows from FR-001: requests read the stored limits | request_while_typing_uses_stored_cost | none |
| FR-005 an emptied field is not "no limit" | the field itself (Qt), page:1092 | empty_field_keeps_limit | right before, kept by the test |
| FR-006 a step is stored at once | the field itself (Qt) | step_is_stored_at_once | right before, kept by the test |
| FR-007 every other number field | the table in [research.md](research.md) | every_field_waits for the Provider studio, the Models page and the parameters | the fields with their own button are judged by reading |
| SC-001 0.25 key by key | FR-001 | cost_typed_key_by_key | none |
| SC-002 6 of 6 fields | FR-001 | every_field_waits | none |
| SC-003 no field of the three pages stores at a key press | FR-001 | every_field_waits | none |
| SC-004 red before, planted faults | T011, T013 | the logs named there | open until both logs exist |
| Story 1: scenarios 1, 2, 3, 4 | as above | cost_typed_key_by_key (1, 2), other_window_does_not_end_cost (3), request_while_typing_uses_stored_cost (4) | none |
| Story 2: scenarios 1, 2 | as above | every_field_waits (1); research.md (2) | 2 by reading |
| Story 3: scenarios 1, 2 | as above | button_takes_typed_limit | none |
