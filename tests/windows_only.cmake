# Windows-only test registry (MG-992, Round 7 L4). Included last by tests/CMakeLists.txt, after every registration.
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
mg_windows_only_tests(REASON "Windows AppContainer sandbox and job-object limits (MG-096) probed by the adversarial worker (chore C47b-2)"
    TESTS test_sandbox)
mg_windows_only_tests(REASON "real Windows Credential Manager target (MG-494 connect), MG-989 tests cover the Linux store (chore C47a)"
    TESTS test_real_validation_connect)
mg_windows_only_tests(REASON "one Windows Credential Manager entry per key label (MG-871), the Linux Secret Service store is covered by test_r7_credential_store (chore C47a)"
    TESTS test_credentials_multikey)
mg_windows_only_tests(REASON "Windows PE loader checks (LoadLibraryExW, .dll names, PE image validation) of the projectM loader, the Linux ELF/dlopen path is covered by MG-990 tests (chore C47a)"
    TESTS test_projectm_loader)
