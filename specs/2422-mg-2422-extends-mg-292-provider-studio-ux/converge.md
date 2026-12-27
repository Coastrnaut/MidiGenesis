# Outside converge: MG-2422

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **gaps**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

The feature is a journey table plus a Qt-free check (src/shell/offline_journey.cpp; include/midigenesis/shell/offline_journey.h:41-51)
over the studio's command and key catalogue (resources/ux/ia-catalogue.json). No product code calls offlineJourney() or
checkJourney(); they are a design-time check by intent (FR-001 "the product MUST hold one journey table"). The window
behaviour the table describes comes from the catalogue keys and the palette route.

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 8-step table | table in src/shell/offline_journey.cpp (data; no product caller by design) | backlog.r8_149.ac01 (tier_gate) Passed | - |
| FR-002 keyboard paths from the catalogue | checkJourney resolves each path against embeddedIaCatalogue() | backlog.r8_149.ac01, backlog.r8_149.ac01_planted (tier_gate) Passed | codes journey.no_keyboard_path / journey.unknown_path checked |
| FR-003 spoken name + announcement | table fields only | ac01 Passed | **gap (medium)**: names and announcements are checked as table strings, not against the live widgets |
| FR-004 no access-key clash | checked against the catalogue's menu-bar keys | ac01 / ac01_planted Passed | journey.key_clash checked |
| FR-005 at most 16 key actions | check counts | ac01 / ac01_planted Passed | journey.too_long checked |
| FR-006 provider studio by keyboard | catalogue `tab:dockProviders/providerStudio` keys "Ctrl+K, Provider studio, Enter" (resources/ux/ia-catalogue.json:1445) -> command palette -> src/gui/palette_routes.cpp:215-225 openSettingDefault | ac01 Passed; test_palette_catalogue (tier_gate) Passed (settingEntriesWithCommandsReachSettings reaches "Provider studio" from the palette) | "Nothing is contacted" checked only in the table (offline_journey_check.cpp:50-51), see FR-003 |
| FR-007 contacts nothing, no consent prompt | no AI/provider/consent command in any step (static) | ac01 Passed (offline_journey_check.cpp:44-45) | **gap (medium)**: no test walks the journey in a window and counts connections or consent prompts |
| FR-008 fails on the MG-292 state | planted catalogue entry tests/resources/offline_journey/mg292-catalogue-entry.json | backlog.r8_149.ac01_planted Passed | - |
| FR-009 missing preference -> Offline; "don't show again" skips step 1 only | offlineJourneyWithoutStartScreen() (offline_journey.h:43) | ac01 Passed (:54) | the Offline default itself is the MG-292 studio's; not re-checked here |
| SC-001 8/8 | as FR-001/003 | ac01 Passed | table only |
| SC-002 <= 16 actions, 0 AI steps | as FR-005/007 | ac01 Passed | table only |
| SC-003 4/4 planted broken journeys | test-only by design | ac01_planted Passed | - |
| SC-004 fails on MG-292 catalogue | as FR-008 | ac01_planted Passed | - |

Gaps: 1 task (medium) covering FR-003, FR-006 (spoken words) and FR-007: the promises are proven on the static table,
not in a running window. Appended as the Phase 6 Convergence task. Egress/consent: the gap is a missing live proof of
"contacts nothing"; no code path found that contacts anything in the offline steps.
