# Outside converge: MG-1077

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **converged**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

| Item | (a) Product caller (entry point -> steps) | (b) Registered gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 catalogue | Qt-free `mg::shell::recoveryMessage/recoveryText` (include/midigenesis/shell/recovery.h:32-34), used by every route below | core.shell_recovery (tier_gate) Passed | every code's cause+action, generic text for unknown codes: checked by core.shell_recovery |
| FR-002 routes show catalogue, keep input, focus | Compose page create: src/gui/simple_compose_page.cpp:341,347 -> showRefusal :438; wizard: src/gui/quick_start_wizard.cpp:229-230; File > Export bundle / production MIDI: src/gui/mainwindow.cpp:962-971 -> exportBundleTo :2510 / exportProductionMidiTo :2895 -> showExportFailure :2493-2507; Compose Export MIDI: simple_compose_page.cpp:212 -> exportMidi :444-470; assistant: src/gui/export_assistant_dialog.cpp:228 | test_recovery_messages (tier_gate) Passed | visible status == catalogue text, focus, typed text kept: checked. shell.simple.key and shell.simple.plan recorded not_run (the page's controls cannot produce them; test_recovery_messages.cpp:200-202), so no product path raises them |
| FR-003 song unchanged | same routes; refusal returns before any commit | test_recovery_messages Passed (hash + revision asserted) | n/a |
| FR-004 listing unchanged, 1 attempt | exportAttempts_ incremented once per route entry (mainwindow.cpp:2511, 2896, 2913, assistant hook :482); staging cleaned in src/export/production_midi.cpp:1145, src/export/package.cpp:1618 | test_recovery_messages Passed (listing, staging, attempts +1 after 2 s) | n/a |
| FR-005 "<cause> <action>", detail in tooltip/log | mainwindow.cpp:2501-2507 (status, tooltip, accessible description, qInfo); simple_compose_page.cpp:466-470 | test_recovery_messages Passed (no code in text, code in tooltip) | checked |
| FR-006 fault test + report JSON | test-only by design (MG_RECOVERY_REPORT written by the test) | test_recovery_messages Passed | read_only_folder recorded not_run on Windows with reason (allowed by FR-006) |
| SC-001 | as FR-001/FR-005 | core.shell_recovery, test_recovery_messages Passed | checked |
| SC-002 | as FR-003/FR-004 | test_recovery_messages Passed | - |
| SC-003 | as FR-004 | test_recovery_messages Passed | - |
| SC-004 | as FR-002 | test_recovery_messages Passed | - |

Notes (low, no task appended): the read-only-folder fault is only simulated on POSIX; on the Windows gate it is
recorded not_run, as FR-006 allows. No money, consent or egress path is touched (brief and export refusals never
contact a provider).

Earlier convergence tasks re-checked: T013 (only listed wizard codes and internal ones go through the catalogue;
field issues keep their words) holds at src/gui/quick_start_wizard.cpp:219-240. T014
`refusedRedirectNamesTheActionAndKeepsTheSong` (tests/qt/test_cloud_regression.cpp:344) runs inside test_cloud_regression
(tier_gate), Passed in join-r1-product.log.
