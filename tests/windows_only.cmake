# Windows-only test registry (MG-992, the platform plan L4). Included last by tests/CMakeLists.txt, after every registration.
# Each entry names the Windows-only facility the test checks. Off Windows these tests are reported "Not Run (Disabled)"
# with the reason in MG_SKIP_REASON; on Windows they run unchanged. A test that fails on Linux because of a product
# portability defect is fixed, never listed here. Checked by governance.r7_windows_only_labels.
include("${CMAKE_CURRENT_LIST_DIR}/cmake/MidiGenesisWindowsOnly.cmake")
mg_windows_only_registry_reset()

mg_windows_only_tests(REASON "Windows DPAPI transcript encryption (CryptProtectData), Linux has the MG-989 cipher tests"
    TESTS test_transcript_dpapi)
mg_windows_only_tests(REASON "Win32 job-object runner (kill-on-close job, error mode, console hosts, private desktop), the POSIX runner only execs the command"
    TESTS governance.job_run)
mg_windows_only_tests(REASON "Windows process start-failure status (0xC0000142 stand-in) of mg_ledger bind"
    TESTS governance.r6_ledger_cpp_bind_start_failure)
# C47c-1 (T10): Windows package and Windows-only registrations (tests/repo_check/batches/r6-281.cmake, r6-282.cmake,
# tests/performance.cmake, tests/qt_headless.cmake, tests/qt/CMakeLists.txt).
mg_windows_only_tests(REASON "Windows ZIP package install check (DLL layout, VC++ runtime, .exe launch paths)"
    TESTS governance.r6_install_without_python)
mg_windows_only_tests(REASON "Windows ZIP package start check (.exe launch plan, clean-PATH launch, 0xC0000135 loader status), Linux and macOS start their packages in linux-ci and the macOS bundle smoke (MG-1734)"
    TESTS backlog.cap_0270.ac05_packaged_start_smoke)
mg_windows_only_tests(REASON "Windows end statuses (0xC0000135 and others) of a program started by the package check (MG-3785), a POSIX exit code has 8 bits"
    TESTS build.package_check_loader_status)
mg_windows_only_tests(REASON "Windows loader path of the troubleshooting guide (Qt6Core.dll missing from PATH, empty platform plugin folder through qt.conf, MG-3840 W7-118)"
    TESTS gui.studio_missing_runtime)
mg_windows_only_tests(REASON "Windows connection-table observer of the launched studio before AI acceptance (MG-585)"
    TESTS release.offline_pre_acceptance)
mg_windows_only_tests(REASON "Windows connection-table observer of the MCP listener rule (MG-3079, R-IDEA-23204)"
    TESTS backlog.r_idea_23204.ac01)
mg_windows_only_tests(REASON "stress fixture tool built only on Windows (psapi process-memory reads of the notes1m fixture run)"
    TESTS perf.stress_fixture_tool_list perf.stress_fixture_tool_write)
mg_windows_only_tests(REASON "Win32 private-desktop headless check of the Qt runners (user32 desktop and window enumeration)"
    TESTS governance.qt_tests_headless)
mg_windows_only_tests(REASON "projectM stand-in library (projectm_stub DLL) built only on Windows, the Linux loader path is covered by MG-990 tests"
    TESTS visualhost.render_missing_package)
mg_windows_only_tests(REASON "Windows AppContainer sandbox and job-object limits (MG-096) probed by the adversarial worker (chore C47b-2)"
    TESTS test_sandbox)
mg_windows_only_tests(REASON "the calls of the real Windows Credential Manager (MG-4831), the Linux store is covered by test_r7_credential_store"
    TESTS real.windows_credential_store real.windows_credential_store_clean)
mg_windows_only_tests(REASON "Windows PE loader checks (LoadLibraryExW, .dll names, PE image validation) of the projectM loader, the Linux ELF/dlopen path is covered by MG-990 tests (chore C47a)"
    TESTS test_projectm_loader)
mg_windows_only_tests(REASON "Windows agent slot workflow of the lead (slot trees under build/windows-msvc and the windows-msvc-release build hint), MAC-TEST-017, fix round F1"
    TESTS governance.r6_agent_slot_cmake)
# MG-981 (lead decision (b), 2026-12-08, reversible): the E15 real-entry dry runs and their equivalence harness measure
# endpoints with the Windows TCP/UDP owner tables (GetExtendedTcpTable, Get-NetTCPConnection -State Bound); off Windows
# mg_evidence_poll answers not_supported (tools/evidence/poll/poll_main.cpp), so these runs have no endpoint census.
mg_windows_only_tests(REASON "Windows TCP/UDP owner-table endpoint poller (GetExtendedTcpTable and the Bound sweep) of the E15 canary egress runs, mg_evidence_poll is not_supported off Windows"
    TESTS research.r6_e15_entry_1 research.r6_e15_entry_2 research.r6_e15_entry_3 research.r6_e15_entry_4
          research.r7_equiv_e15)
# The experiment review package (scripts/experiments/review) starts the Windows binaries by their .exe names
# (midigenesis.exe, midigenesis_studio_core.exe, midigenesis_mcp.exe), so tests/cli/CMakeLists.txt registers its tests
# on Windows only. Listed here so off Windows they appear in the registry with present 0 and checks that read the
# registry (governance.gate_core_step_dropped_list) know they are Windows-only, not missing. On Windows they exist only
# with MG_EXPERIMENT_PYTHON, so a Windows configuration without it lists none (no stale registry name).
if(NOT WIN32 OR MG_EXPERIMENT_PYTHON)
    mg_windows_only_tests(REASON "experiment review package (scripts/experiments/review) starts the Windows .exe binaries by name, registered on Windows only"
        TESTS core.experiment_contract core.experiment_entry_points core.review_stdio_parity cli.score_audit cli.term_explanation core.experiment_card
              core.experiment_audibility_guard core.experiment_silent_keys core.experiment_register cli.chart_accept cli.events
              cli.industrial_profile cli.occurrence_lock_review cli.chart_velocity_official cli.chart_score_batch
              cli.morph_score_batch cli.morph_score_deep cli.sound_parity cli.industrial_keymap
              cli.review_scripts.blocked_key cli.review_scripts.quiet_key cli.review_scripts.sound_parity
              cli.review_scripts.target_rules)
endif()
# cli.experiment_atomic_bundles is the same kind of test, but tests/cli/regress_cases.txt names it as a product regression
# guard ("windows: cli.experiment_atomic_bundles", MG-3681), and a guard carries no windows_only label. So it is listed
# off Windows only: there it is not registered (registry present 0, no label to add), and on Windows it stays unlabelled.
if(NOT WIN32)
    mg_windows_only_tests(REASON "experiment review package (scripts/experiments/review) starts the Windows .exe binaries by name, registered on Windows only"
        TESTS cli.experiment_atomic_bundles)
endif()
