# Quickstart: MG-1314

Prerequisite: an agent Release build (`agent-ninja-release`) of mg_core_tests.

1. `ctest --preset agent-ninja-release -R "^backlog\.cap_0028\.ac01_show_billed_spend_apart_booked_reser$"` → pass: on a
   planted session (two completed with reported cost, one open, one uncertain, one completed without usage, one released,
   one billed with unknown cost) the view, `budget show` and the activity summary each show billed and booked amounts
   equal to an independent sum; the planted combined-only display is caught.
2. Regression: `ctest -R "^(core\.cost_token_view|core\.ai_activity|cli\.r6_studio_provider|core\.r6_studio_provider_select|core\.r6_studio_(consent_flag|no_fallback))$"` pass unchanged.
No step contacts a provider; every attempt is planted on a MemoryWorkspaceStore with mock profile ids.
