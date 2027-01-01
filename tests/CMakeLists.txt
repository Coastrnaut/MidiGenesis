# Test layout: core_standalone (no Qt, proves MG-009 boundary) + QtTest suites per module. Every test program is
# declared with mg_test_program(<runner> <name> ...) and linked into one of three runners (mg_core_tests, mg_qt_tests,
# mg_studio_tests); see tests/cmake/MidiGenesisTestRunners.cmake.
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/MidiGenesisTestRunners.cmake")
# MG-1034: test families declared once (mg_param_tests), each case with its own TEMP folder under <build>/test-temp.
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/MidiGenesisParamTests.cmake")
set(MG_FIXTURE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
# Chore C47c-1: separator after ${MG_QT_BIN_DIR} in test ENVIRONMENT "PATH=..." values. On Windows it is the escaped
# list separator, so every generated string is the same as the former literal "\;"; elsewhere PATH joins with ':'.
if(WIN32)
    set(MG_TEST_PATH_SEP "\;")
else()
    set(MG_TEST_PATH_SEP ":")
endif()
# MG-639: compiler cache and Qt code-generation guard checks (script mode).
include("${CMAKE_CURRENT_SOURCE_DIR}/build.cmake")
# MG-966 (Round 7 HA): converted-test helper mg_r7_converted_test(), mg_test_harness and the harness CTests;
# before the per-area includes so their registrations can use the helper.
include("${CMAKE_CURRENT_SOURCE_DIR}/harness/harness.cmake")

# MG-652 (RP-167 P4): this file holds no add_test. Tests are registered in per-area lists
# tests/<area>/CMakeLists.txt (included below in the original order) or the tests/*.cmake topic files;
# a new area adds one file and one include line. See docs/lab/engineering/rounds/round6/process-rules.md.

include("${CMAKE_CURRENT_SOURCE_DIR}/core/CMakeLists.txt")

include("${CMAKE_CURRENT_SOURCE_DIR}/mcp/CMakeLists.txt")

include("${CMAKE_CURRENT_SOURCE_DIR}/workspace/CMakeLists.txt")

include("${CMAKE_CURRENT_SOURCE_DIR}/evaluation/CMakeLists.txt")

include("${CMAKE_CURRENT_SOURCE_DIR}/generators/CMakeLists.txt")

include("${CMAKE_CURRENT_SOURCE_DIR}/midi/CMakeLists.txt")  # MG-3545

include("${CMAKE_CURRENT_SOURCE_DIR}/playback/CMakeLists.txt")

include("${CMAKE_CURRENT_SOURCE_DIR}/orchestration/CMakeLists.txt")

# the refactor plan MG-1109: the scoped paid request builder.
include("${CMAKE_CURRENT_SOURCE_DIR}/evolution/CMakeLists.txt")

include("${CMAKE_CURRENT_SOURCE_DIR}/qt/CMakeLists.txt")

include("${CMAKE_CURRENT_SOURCE_DIR}/policy/CMakeLists.txt")

include("${CMAKE_CURRENT_SOURCE_DIR}/governance/CMakeLists.txt")
# MG-1201: the narrowed gate core test step and its dropped list.
include("${CMAKE_CURRENT_SOURCE_DIR}/governance/gate_core_step/gate_core_step.cmake")

# MG-836: repository checks of mg_repo_check (helpers, batch parity, one list per batch under batches/).
include("${CMAKE_CURRENT_SOURCE_DIR}/repo_check/CMakeLists.txt")

include("${CMAKE_CURRENT_SOURCE_DIR}/catalog/CMakeLists.txt")

include("${CMAKE_CURRENT_SOURCE_DIR}/cli/CMakeLists.txt")
# MG-684: machine-readable studio command catalog (core, cli and governance checks of one program).
include("${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/catalog/catalog.cmake")
# MG-685: provider, consent and budget studio commands.
include("${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/provider/provider.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/consent/consent.cmake")  # MG-896
# MG-692: tool contract audit.
include("${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/toolsafety/toolsafety.cmake")
# MG-871: multi-key Claude key ring and announced key rollover.
include("${CMAKE_CURRENT_SOURCE_DIR}/ai/multikey/multikey.cmake")
# MG-1154: untrusted musical-text and tool-output boundary.
include("${CMAKE_CURRENT_SOURCE_DIR}/ai/boundary/boundary.cmake")
# MG-1155: provider capability fingerprint.
include("${CMAKE_CURRENT_SOURCE_DIR}/ai/capability/capability.cmake")
# MG-1227: statistics-only content scope for role tools.
include("${CMAKE_CURRENT_SOURCE_DIR}/ai/scope/scope.cmake")
# MG-1228: provider call identity records.
include("${CMAKE_CURRENT_SOURCE_DIR}/ai/identity/identity.cmake")
# MG-1254: optional grammar-constrained MGL decoding.
include("${CMAKE_CURRENT_SOURCE_DIR}/ai/grammar/grammar.cmake")
# MG-1235: album shared-bible arm.
include("${CMAKE_CURRENT_SOURCE_DIR}/ai/album/album.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/keys/keys.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/qt/real_store/real_store.cmake")  # MG-4831
include("${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/roles/roles.cmake")  # MG-688
include("${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/reports/reports.cmake")  # MG-2992, 3038, 3039, 3048, 3050
include("${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/critique/critique.cmake")  # MG-731
include("${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/parity/parity.cmake")  # MG-732
include("${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/docs/docs.cmake")  # MG-738
include("${CMAKE_CURRENT_SOURCE_DIR}/r6/toolsafety/propose_only/propose_only.cmake")  # MG-699
include("${CMAKE_CURRENT_SOURCE_DIR}/r6/toolsafety/fuzz/fuzz.cmake")  # MG-698
# MG-835: exact CLI exit codes, test-suite honesty and end-user failure paths.
include("${CMAKE_CURRENT_SOURCE_DIR}/r6/end_user_paths/end_user_paths.cmake")
# the platform plan G5b (MG-927..929): validity sets (critique set, paraphrase audit, plan fields, key batch, level checks).
include("${CMAKE_CURRENT_SOURCE_DIR}/r7/validity_sets/validity_sets.cmake")

# MG-837: mg_ledger round trip, validate differential and harness negative tests.
include("${CMAKE_CURRENT_SOURCE_DIR}/ledger_cpp/CMakeLists.txt")
# MG-1038 (F11-2): product SMF writer/reader against the independent oracle (export.smf_contract).
include("${CMAKE_CURRENT_SOURCE_DIR}/export/smf_contract/CMakeLists.txt")
# MG-1041 (the refactor plan F11-5): bundle staging, replace consent, safe names, repeat identity (export.bundle_safety).
include("${CMAKE_CURRENT_SOURCE_DIR}/export/bundle_safety/CMakeLists.txt")
# MG-1530/MG-1533: export owner checks (backlog.cap_0175, backlog.cap_0178).
include("${CMAKE_CURRENT_SOURCE_DIR}/export/export_owner.cmake")
# MG-1088 (the refactor plan F22-1): REAPER report schema 2, exact note/event comparator (daw.reaper_schema2_exact).
include("${CMAKE_CURRENT_SOURCE_DIR}/daw/CMakeLists.txt")
# MG-1059..1071 (the refactor plan F14-F16): scoped regeneration, proposals and undo, region context, motif development.
include("${CMAKE_CURRENT_SOURCE_DIR}/regen_scope.cmake")
# MG-1092 (the refactor plan F40-A): reliability cases (crash save, races, write failure, malformed input, process cleanup) and the fault map.
include("${CMAKE_CURRENT_SOURCE_DIR}/reliability/CMakeLists.txt")
# MG-1140 (the refactor plan): listening packet draw, loudness and excerpt checks (label listen).
include("${CMAKE_CURRENT_SOURCE_DIR}/analysis/listening/CMakeLists.txt")
include("${CMAKE_CURRENT_SOURCE_DIR}/export/loudness/CMakeLists.txt")
# MG-906 (the platform plan G1): mg_evidence skeleton and guard (later G1/G2/G6/OA-OD commands add their tests there).
include("${CMAKE_CURRENT_SOURCE_DIR}/evidence/CMakeLists.txt")

include("${CMAKE_CURRENT_SOURCE_DIR}/mgl/CMakeLists.txt")

include("${CMAKE_CURRENT_SOURCE_DIR}/regression/CMakeLists.txt")

# MG-3056, MG-2999: how the parts are played.
include("${CMAKE_CURRENT_SOURCE_DIR}/analysis/CMakeLists.txt")

include("${CMAKE_CURRENT_SOURCE_DIR}/fluidsynth/CMakeLists.txt")
include("${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/listen/listen.cmake")  # MG-1140

# Studio 2.0 layered piano roll model and render contract (MG-407..MG-410): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/pianoroll.cmake")

# Studio 2.0 arrangement timeline read model (MG-432..MG-436): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/timeline.cmake")

# Studio 2.0 workspace bridges (MG-327..MG-331): document, MGL, workbench, composer session and MCP bridges.
include("${CMAKE_CURRENT_SOURCE_DIR}/workspace_bridges.cmake")

# Studio 2.0 workspace integration (MG-333): legacy import into a new workspace (Qt-free).
include("${CMAKE_CURRENT_SOURCE_DIR}/workspace_import.cmake")
# Studio 2.0 persistent versions (MG-377..MG-381): revision graph, metadata, persistent undo, named versions, branches.
include("${CMAKE_CURRENT_SOURCE_DIR}/workspace_versions.cmake")
# Studio 2.0 versions and alternatives (MG-382..MG-386): branch switch, version diff, selective merge, conflicts, restore.
include("${CMAKE_CURRENT_SOURCE_DIR}/workspace_alternatives.cmake")
# Merge faults of the 2026-12-22 re-check (MG-4155, MG-4156, MG-4120, MG-4109).
include("${CMAKE_CURRENT_SOURCE_DIR}/merge_faults_r7.cmake")
# Studio 2.0 candidate decisions (MG-507..MG-511): keep as alternative, selective acceptance, reject and retain, export.
include("${CMAKE_CURRENT_SOURCE_DIR}/candidate_decisions.cmake")
# Studio 2.0 agent contribution visualization (MG-467..MG-481): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/agentviz.cmake")
# Studio 2.0 arrangement editing (MG-437..MG-441): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/arrangement.cmake")

# Studio 2.0 AI composer workspace review (MG-452..MG-456): plan editing, region instructions, approval inbox, proposal
# detail and inline correction (Qt-free checks in every preset).
include("${CMAKE_CURRENT_SOURCE_DIR}/composer_review.cmake")

# Studio 2.0 agent contribution visualization (MG-472..MG-476): findings, handoffs, conflicts, result summaries and stage
# history (Qt-free checks in every preset).
include("${CMAKE_CURRENT_SOURCE_DIR}/agent_insight.cmake")

# Studio 2.0 candidate comparison and audition (MG-497..MG-501): candidate browser, note diff, side-by-side roll, A/B
# playback and loop region audition (Qt-free checks in every preset).
include("${CMAKE_CURRENT_SOURCE_DIR}/candidate_comparison.cmake")

# MG-2787: the accessibility gate extended to canvas text contrast, panel reading order and tree rules (Qt-free part).
include("${CMAKE_CURRENT_SOURCE_DIR}/accessibility_gate_ext.cmake")

# Studio 2.0 agent visualization controls (MG-477..MG-481): filters, queue controls, per-role configuration, reviewer
# dashboard and the visualization integration (Qt-free checks in every preset).
include("${CMAKE_CURRENT_SOURCE_DIR}/agent_controls.cmake")

# Studio 2.0 saving and recovery (MG-342..MG-346): autosave, checkpoints, WAL maintenance, shutdown, startup recovery.
include("${CMAKE_CURRENT_SOURCE_DIR}/workspace_saving.cmake")

# Studio 2.0 usability and fault-injection testing (MG-558..MG-562): process kills at exact acknowledged points.
include("${CMAKE_CURRENT_SOURCE_DIR}/fault_injection.cmake")

# Studio 2.0 storage fault injection (MG-563..MG-567): disk/access faults, corruption, races, consent race, portability.
include("${CMAKE_CURRENT_SOURCE_DIR}/fault_storage.cmake")

# Studio 2.0 Studio 2.0 shell (MG-392..MG-396): Qt-free shell checks in every preset; studio shell tests serial.
include("${CMAKE_CURRENT_SOURCE_DIR}/shell.cmake")

# Studio 2.0 AI composer workspace controls (MG-457..MG-461): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/composer_controls.cmake")

# Studio 2.0 performance and large projects (MG-542..): measurement tools, report checkers and smoke passes.
include("${CMAKE_CURRENT_SOURCE_DIR}/performance.cmake")

# Studio 2.0 usability and fault-injection testing (MG-552..): scripted journey harness, report checker and smoke.
include("${CMAKE_CURRENT_SOURCE_DIR}/usability.cmake")

# Studio 2.0 AI composer workspace (MG-447..): Qt-free composer checks in every preset; composer panel tests serial.
include("${CMAKE_CURRENT_SOURCE_DIR}/composer.cmake")

# AI song flow (MG-592, MG-593): Qt-free planner check in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/ai_song_flow.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/orchestration/song_outcome/song_outcome.cmake")
# Refused plan retention (MG-624).
include("${CMAKE_CURRENT_SOURCE_DIR}/refused_plan.cmake")
# Prompt kit in the product (MG-625).
include("${CMAKE_CURRENT_SOURCE_DIR}/prompt_kit.cmake")
# Songwriter guide in role prompts (MG-628).
include("${CMAKE_CURRENT_SOURCE_DIR}/songwriter_guide.cmake")

# Two-order pairwise LLM judge (MG-631): Qt-free check and offline CLI flip-rate report in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/pairwise_judge.cmake")
# Provider batch campaigns (MG-633): Qt-free check in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/provider_campaign.cmake")

# Owner preference loop (MG-632): Qt-free check and offline CLI on synthetic fixtures in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/preference_loop.cmake")
# B5 research binary drop governance.lab_bin_drop: mg_repo_check lab-bin, tests/repo_check/batches/r6-284.cmake (MG-859).
# Song and album guide (MG-640): checked against the live catalogues of the built tools.
include("${CMAKE_CURRENT_SOURCE_DIR}/song_album_guide.cmake")
# Scripted journeys (MG-641): mocked-provider journeys with recorded oracles.
include("${CMAKE_CURRENT_SOURCE_DIR}/scripted_journeys.cmake")
# Integration and reconciliation (MG-643): handoff checker and the reconciliation summary tests.
include("${CMAKE_CURRENT_SOURCE_DIR}/reconciliation_notes.cmake")
# Whole-mix register planner (MG-638): Qt-free check and CLI smoke in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/register_planner.cmake")
# Research mismatch items 11a and 12: brief adherence and the full-song revision loop as product routes.
include("${CMAKE_CURRENT_SOURCE_DIR}/brief_adherence.cmake")
# MG-1054: finding record and actual-event checks (Qt-free).
include("${CMAKE_CURRENT_SOURCE_DIR}/findings.cmake")
# MG-1056: hook candidates and their checks (Qt-free).
include("${CMAKE_CURRENT_SOURCE_DIR}/hook_checks.cmake")
# MG-1063: rhythm guide, guided bass, swing and the coordinated song route (Qt-free).
include("${CMAKE_CURRENT_SOURCE_DIR}/rhythm_guide.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/dynamics_articulation.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/additive_meter.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/song_from_source.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/song_from_source_meter.cmake")
# MG-1057: finding repair refused inside protected scope (Qt-free).
include("${CMAKE_CURRENT_SOURCE_DIR}/findings_repair.cmake")
# MG-1055: inspector findings (Qt-free).
include("${CMAKE_CURRENT_SOURCE_DIR}/inspector_findings.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/revision_route.cmake")

# Studio 2.0 candidate comparison feedback (MG-502..MG-506): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/candidate_feedback.cmake")

# AI-first studio (MG-585 online-offer policy, MG-586 start screen): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/online_offer.cmake")

# AI song flow (MG-594, MG-595): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/ai_actions.cmake")

# AI-first documentation and learning (MG-603 guided tour): Qt-free check in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/guided_tour.cmake")
# AI-first workspace reorganization (MG-596 Studio pages, MG-597 Panels tab, MG-600..MG-602 Review hub, Settings window,
# Simple and Professional levels): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/studio_pages.cmake")

# Per-metric validity record (MG-646): metric cards in the registry and the generated validity table.
include("${CMAKE_CURRENT_SOURCE_DIR}/metric_validity.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/mock_provider_faults.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/registry_report.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/adherence.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/mgl_musician.cmake")  # MG-2238
include("${CMAKE_CURRENT_SOURCE_DIR}/privacy_provider.cmake")  # MG-2299, MG-2574, MG-2620, MG-2623, MG-1325, MG-1330
include("${CMAKE_CURRENT_SOURCE_DIR}/originality_screen.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/screen_alerts.cmake")  # MG-3348
include("${CMAKE_CURRENT_SOURCE_DIR}/section_contrast_parts.cmake")  # MG-3040
include("${CMAKE_CURRENT_SOURCE_DIR}/mgl_schema_provider.cmake")  # MG-3438
include("${CMAKE_CURRENT_SOURCE_DIR}/screen_modes_core.cmake")  # MG-1241..1245
include("${CMAKE_CURRENT_SOURCE_DIR}/originality_error_rates.cmake")  # MG-3807
include("${CMAKE_CURRENT_SOURCE_DIR}/campaign_guards.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/task_runs.cmake")  # MG-2188, MG-3019, MG-2802, MG-2538, MG-2975, MG-3110
include("${CMAKE_CURRENT_SOURCE_DIR}/temp_root.cmake")  # MG-4426
include("${CMAKE_CURRENT_SOURCE_DIR}/qt_headless.cmake")
# Platform and tooling G4 (MG-920..MG-923): analysis-output commands (form score, seam table, lock cases, auto trace, attributes).
include("${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/analyze_outputs/analysis_outputs.cmake")
# the platform plan group L3 (MG-989..MG-991): Linux Qt services and hosts on the platform seams.
include("${CMAKE_CURRENT_SOURCE_DIR}/r7/linux_qt/linux_qt.cmake")

# Build/test speed-up: these ledger case-set tests (tests/ledger_cpp, run by mg_ledger since MG-870) keep PROCESSORS 4,
# which reserves 4 slots for each in the ctest -j budget.
if(Python3_EXECUTABLE)
    set_tests_properties(governance.quality_gate_negative PROPERTIES PROCESSORS 4)
endif()

# MG-3840: window user flows (gui.window_user_flows, gui.studio_missing_runtime).
include("${CMAKE_CURRENT_SOURCE_DIR}/gui/window_user_flows.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/gui/studio_own_profile.cmake")  # MG-5234
include("${CMAKE_CURRENT_SOURCE_DIR}/privacy_provider_r7.cmake")  # R7-G006 (privacy and provider, local models)
include("${CMAKE_CURRENT_SOURCE_DIR}/private_marks.cmake")        # MG-4303, MG-4338 to MG-4342 (private marks)

# Link every mg_test_program into its runner (mg_core_tests, mg_qt_tests, mg_studio_tests).
# MG-1035 (refactor group F25): native fixtures replacing recorded entry archives (pilot E07); declares a core-runner program, so
# it sits before mg_finalize_test_runners().
include("${CMAKE_CURRENT_SOURCE_DIR}/fixtures/native/native_fixtures.cmake")
mg_finalize_test_runners()

# Host-independent studio tests (MG-535/MG-536 follow-up): without a stored choice the studio follows the Windows text
# size and "Show animations in Windows". Every test of this directory pins those readings to the Windows defaults
# (100 %, animations on) so results do not depend on the machine that runs them; tests that need system following
# inject values or call setSystemPrefsModeForTest(Follow) (src/gui/system_prefs.h). Called at the end of this directory, so it
# sees every test, late includes and deferred registrations too; governance.own_consent_store fails when a test is left out.
function(_mg_tests_own_places)
    get_property(_mg_all_tests DIRECTORY PROPERTY TESTS)
    if(_mg_all_tests)
        set_property(TEST ${_mg_all_tests} APPEND PROPERTY ENVIRONMENT "MIDIGENESIS_TEST_SYSTEM_PREFS=neutral")
        # MG-4149: no test uses the private name list of the person whose computer it runs on.
        set_property(TEST ${_mg_all_tests} APPEND PROPERTY ENVIRONMENT "MIDIGENESIS_NAME_LIST=none")
        # MG-896: every test gets its own consent store file, so no test reads or writes the person's real store (and tests
        # do not see each other's grants). Song grants are bound to a random per-song anchor, so repeated runs are independent.
        # MG-4365: and a folder of its own, because the withdrawals lie beside the store: one test's must not cover another's grants.
        foreach(_mg_t IN LISTS _mg_all_tests)
            string(MAKE_C_IDENTIFIER "${_mg_t}" _mg_t_file)
            set_property(TEST ${_mg_t} APPEND PROPERTY ENVIRONMENT "MIDIGENESIS_CONSENT_STORE=${CMAKE_CURRENT_BINARY_DIR}/test-consent/${_mg_t_file}/consent-store.json")
            # MG-4227: the command line follows the studio's stored Offline; no test reads the person's studio settings (this file does not exist).
            set_property(TEST ${_mg_t} APPEND PROPERTY ENVIRONMENT "MIDIGENESIS_STUDIO_SETTINGS=${CMAKE_CURRENT_BINARY_DIR}/test-consent/${_mg_t_file}/studio-settings.ini")
        endforeach()
    endif()
endfunction()
cmake_language(DEFER CALL _mg_tests_own_places)

include("${CMAKE_CURRENT_SOURCE_DIR}/oracles/CMakeLists.txt")

# MG-4879: the start guard of every test program outside the runners, the build's program list and core.test_program_guard.
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/MidiGenesisTestPrograms.cmake")

# MG-1204: shards 2..4 of the two heavy studio client checks (recorded by the client feature file).
include("${CMAKE_CURRENT_SOURCE_DIR}/operator_shards.cmake")

# MG-992 (the platform plan L4): Windows-only registry; keep last (it marks tests registered above).
include("${CMAKE_CURRENT_SOURCE_DIR}/windows_only.cmake")
# MG-1014: test tiers (labels every test; keep this the last line so all tests are registered first).
include("${CMAKE_CURRENT_SOURCE_DIR}/tiers.cmake")
