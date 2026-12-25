# Converge: MG-1317 (group 19, 2026-12-24)

- Date: 2026-12-24 (EST). Commit: the spec wording commit 29719fe748 on feat/group-19-studio-window; no product code.
- Outcome: LEFT OUT in this group run. Nothing of FR-001..FR-009 is built; the feature stays pending.
- Why: time; the group built MG-4287, 1620, 1294, 1315, 1310, 1365, 1367 (AC-2, AC-5), 1316 and 1320 first.
- Spec change made here (clarification, no FR id changed): FR-001 names the product's three network modes as the settings
  page shows them ("Offline (no network)", "Local only (this machine)", "Approved remote providers (HTTPS allowlist)",
  src/gui/panels.cpp:571-575); "Local only" also reaches an approved LAN server (src/qt/netpolicy.cpp:185, research R161).
- Owner text (needs the owner's yes before it is built): FR-007 changes the start screen's AI choice description
  (src/shell/start_screen.cpp startItems) to a sentence that says where and when contact happens. Planned sentence:
  "Recommended. Contacts the AI provider from this computer, only after you connect: nothing is contacted until you
  accept, and you can always compose offline." Today's text stays until the owner approves it.
- Code checked against the plan: FR-006's headline sits in src/gui/composer_session.cpp:1005-1016 (finishRefresh); the
  RoleOutcome source field is include/midigenesis/orchestration/coordinator.h:190-201. Appending the offline-role
  sentence changes every finished session headline, so the existing headline tests must be read first (golden text).

| FR / SC | Status | Entry point (file:line) | Test |
|---|---|---|---|
| FR-001, FR-002 network mode alert | not built | src/gui/ai_connection.cpp configurationChanged | backlog.cap_0031.ac01 (planned) |
| FR-003 settings reset alert | not built | src/gui/ai_connection.cpp installStudioAiConnection | backlog.cap_0031.ac02 (planned) |
| FR-004, FR-005 data sent by destination | not built | src/gui/provider_studio.cpp studioSendReport | backlog.cap_0031.ac03 (planned) |
| FR-006 offline roles in the headline | not built | src/gui/composer_session.cpp:1014 | backlog.cap_0031.ac04 (planned) |
| FR-007 start choice says where and when | owner text | src/shell/start_screen.cpp startItems | backlog.cap_0031.ac05 (planned) |

Acceptance (research template): no PATH exists yet for any point; each is not counted as met (rule 4) and waits for the
next run of this id.
