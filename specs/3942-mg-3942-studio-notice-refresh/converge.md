# Outside converge: MG-3942

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **converged**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Entry point: studio window "AI settings" (AiConnectionWiring opens the window, src/gui/ai_connection_wiring.cpp:205-215 ->
createAiSettingsPage :141-152, alerts posted to the window's alert center :148-149) -> AiSettingsPage: mark
`aiPrivacyStale` (src/gui/ai_settings_page.cpp:181), Refresh notice `aiPrivacyRefresh` (:187), 2 s timer while shown
(:193-196, started :503, stopped :496) -> checkNotice() :465.

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 keep shown notice, check against current | checkNotice :465 via timer / showEvent | test_ai_settings_notice_refresh (tier_gate) Passed (currentHasNoMark, changesAreMarked) | - |
| FR-002 "Out of date: N line(s) ..." | checkNotice | same, Passed | exact mark text checked |
| FR-003 plain line names | noticeLineName | same, Passed | names checked |
| FR-004 text unchanged while out of date | checkNotice sets only the mark | same, Passed | - |
| FR-005 Refresh rebuilds and clears | :187 button | same, Passed (refreshClearsTheMark) | - |
| FR-006 no mark when no difference; own changes rebuild | checkNotice | same, Passed (currentHasNoMark, offlineHasNothingToMark) | - |
| FR-007 one alert per new state | :209 deps_.post -> alert center (ai_connection_wiring.cpp:148-149) | same, Passed (alertOncePerState) | alert text checked |
| FR-008 no connection, detection or key test | checkNotice/refresh are local | same, Passed (nothingIsContacted: 50+50, 0 detections, 0 key tests) | - |
| FR-009 accessible "Notice status" | :181 | same, Passed | - |
| FR-010 mark blocks nothing | - | same, Passed | - |
| SC-001..SC-004, SC-006 | as above | test_ai_settings_notice_refresh Passed | - |
| SC-005 old page checks | - | test_ai_settings_page (tier_gate) Passed | - |

Privacy: the feature tells the person when the shown privacy notice no longer matches what would be sent; checks make no
outbound connection (tested). No gap.
