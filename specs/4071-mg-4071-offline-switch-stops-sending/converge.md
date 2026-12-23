# Converge: MG-4071 (2026-12-22, batch P, by reading)

Outcome: the code meets the 7 FR. SC-006 is not met: no log exists of the test failing on the unfixed build (T003 stays open).
Two test gaps were reported to the lead, not ticked (rows FR-003 and FR-005). Checked against src/gui/ai_connection.h/.cpp and
tests/gui/test_offline_switch_stops_sending.cpp (cited as test:line).

| Item | Met by (code) | Test | Gap |
|------|---------------|------|-----|
| FR-001 | ai_connection.cpp:261-272 the route key ends with `networkSettingsKey(net)` read from the settings file; :849-854 mode, every host:port, every LAN server:port in stored order | test:266-292 routeKeyHasNetwork; test:205-214 a writer outside the panel | none |
| FR-002 | ai_connection.cpp:880 `providerChanged` reaches `networkSettingsChanged` (:559-577), which calls `configurationChanged()` (drops `chain_`, `verbChain_`, `verbApiRoute_`) | test:185-201 offlineFromModelsPanel; test:231-263 host and LAN server removed | none |
| FR-003 | ai_connection.cpp:564-575 cancels each kept chain and the API route built with other settings before they are dropped | test:217-227 the waiting request ends within 10 s, 3 requests, nothing resent | gap (test): "what already arrived is kept" is not asserted |
| FR-004 | ai_connection.cpp:576 `configurationChanged()` only when a kept key differs (`stale`) | test:239-247 kept while nothing changes (`chainsBuilt` unchanged) | none |
| FR-005 | ai_connection.cpp:894-896 `verbApiRoute()` null when `verbApiNetKey_` differs; :898-903 replaced and cancelled; :925 recorded | none: no case builds the API verb route session | gap (test): FR-005 is met by reading only |
| FR-006 | spec.md Inventory (12 places, file:line, same-fault column) and Assumptions | by reading | none |
| FR-007 | the planted loopback MOCK server, in-memory key store with no key | test:2, :129, :236 (the LAN server and host are never contacted), :262-263 | none |
| SC-001 | as FR-002 | test:199-201 0 new connections, `net.offline` or offline mode named | none |
| SC-002 | as FR-001 | test:212-214 | none |
| SC-003 | as FR-003 | test:222-227 | none |
| SC-004 | as FR-001/002 | test:251, :260 (2 of 2) | none |
| SC-005 | in-test planted keys | test:288-291; product plants `MG_PLANT_4071_KEY_WITHOUT_NETWORK` and `_KEY_MODE_ONLY` caught (plan.md Results) | none |
| SC-006 | - | after the fix: evidence/after-fix.log | gap: the before-fix failing log (T003) was never made |
| US1 | as FR-001/002 | test:185-214 | none |
| US2 | as FR-003 | test:217-227 | as FR-003 |
| US3 | as FR-001/005 | test:231-263 | as FR-005 |
