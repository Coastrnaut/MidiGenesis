# RESUME MG-3080 (and the open build/test work of the whole group)
Done: MG-3080 specify..implement, T001-T008 (not built). MG-2319/2320/2991/2614 built and 41 targeted tests green at a518403b14.
Open (build/test only; the build token was taken by gate MG-1807, so the queued build was stopped):
1. Build: cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis midigenesis_ws midigenesis_studio_core (configure already re-run after audit_cost.cpp / mg3080 test).
2. Fix expectation in tests/core_standalone/musicxml_import_check.cpp:316 (backlog.cap_0500b.ac01): the 1930-tick note now keeps its onset (MG-2319 attack) and legato is carried (MG-2991), so note_start/articulation counts change; print r.losses, set the new counts, note the reason.
3. Re-run export_guard_check exclude_muted (backlog.cap_0174.ac01) after the per-track index fix in package.cpp; regenerate tests/fixtures/r6_export/planted.export_report.json (per-track key items removed) and update its version note hash in tests/cli/CMakeLists.txt.
4. Tests: ^(backlog\.r8_04[67]\.|backlog\.r8_341\.|backlog\.cap_export_roundtrip_report\.|backlog\.rr19_0014\.|backlog\.cap_0500b|backlog\.cap_0174|export\.|cli\.r6_export|cli\.r6_audit_export$|core\.musicxml_|core\.r6_export|core\.r6_studio_catalog|ws\.import\.) plus the studio/CLI suites.
5. Governance: interface index write+check (schema midigenesis.roundtrip_report, --roundtrip-report, studio.usage.reservations), test honesty, ^governance\.(interface_index|r6_test_honesty)$.
6. Tick MG-2319 T001-T019, MG-2320 T006, MG-2991 T009-T010, MG-2614 T008, MG-3080 T009; converge each id; delete each RESUME.md; git merge main once; rerun targeted tests.
