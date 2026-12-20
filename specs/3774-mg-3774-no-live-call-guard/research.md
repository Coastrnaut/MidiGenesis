# Research: MG-3774 live-call guard

## R1 Choke points
- **Decision**: enforce in `guardedPostJson` (src/qt/llm.cpp) and at each Claude Code program start (`runClaudeCli`,
  `CliStudioRoute::readUsage`, `CliStudioRoute::findProgram`, the tool-bridge client `cli_tool_loop.cpp`).
- **Rationale**: every HTTP provider (Claude, compatible, LM Studio, detection, model listing, connect service) calls
  `guardedPostJson` (grep of src/qt); QNetworkAccessManager and the plain-socket GET live only there. The program is
  started by QProcess in exactly those four places. The provider factory builds providers that use these, so a factory
  check would be redundant (clarification 1).
- **Alternatives**: a factory-level refusal (misses the usage reader, connect service and detection); a QProcess wrapper
  for all programs (would also hit unrelated helper processes).

## R2 Where the HTTP refusal sits
- **Decision**: after `evaluateEndpoint` (pure, no I/O) and before any name lookup with the system resolver; when the
  request injects a resolver (planted DNS tests), after the resolved-address checks and before the network object.
- **Rationale**: existing policy refusals keep their codes (tests of net.* codes unchanged); no real lookup or
  connection happens for an unplanted target.

## R3 What a planted stand-in is
- **Decision**: (a) programs: the file contains the planted marker bytes, compiled into the three test runners'
  `main` and printed by `<runner> --planted-marker`; (b) HTTP: a loopback literal (127.0.0.0/8, ::1) or `localhost` with a
  port in `MG_PLANTED_STAND_IN_PORTS` (comma list). `mgtest::MockHttpServer` registers its port on listen; a test may
  call `mg::ai::registerPlantedStandInPort` for a port it plants by hand. Registration appends to the process environment,
  so child processes started afterwards inherit it.
- **Rationale**: the marker travels with the file (copies and renames stay planted) and cannot be in Claude Code; the
  self-declared `CliProgram::fake` flag is not trusted. Ports of in-test servers are ephemeral; LM Studio's default port
  is never registered unless a test plants it.
- **Alternatives**: a sidecar file next to the fake (breaks on copies, needs build steps); trusting `fake` (a mislabelled
  real program would pass); allowing all loopback (a running LM Studio would be reached by tests).
- The product binaries do not carry the contiguous marker: the guard builds it from two pieces at run time.

## R4 Central CTest mechanism
- **Decision**: `cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL ...)` in the top-level CMakeLists walks every
  directory (`SUBDIRECTORIES`) and appends `MG_NO_LIVE_CALLS=1` to `ENVIRONMENT` of every test with
  `set_property(TEST ... DIRECTORY ...)` (CMake 3.28; CI requires 3.29). Deferred, so it runs after every test is
  registered, including late includes and other deferred registrations, and appended last, so it wins over an
  earlier value.
- **Alternatives**: test-preset `environment` (missed by plain `ctest` and not visible in the listing); CTestCustom
  (cannot set environment); overriding `add_test` (fragile).

## R5 Governance check
- **Decision**: `mg_repo_check no-live-calls --ctest-json FILE` (C++, shares the CTest listing reader of test-honesty);
  CTest `governance.no_live_calls_env` writes the listing with `ctest --show-only=json-v1`, runs the check, then plants
  a listing with one test without the switch and expects failure naming it. No exception list.

## R6 Usage reader argument rule and "no shell"
- **Decision**: `checkUsageReportArgs(args)`: `-p` appears exactly once and the next item is exactly `/usage`; otherwise
  `cli.usage.bad_argument`, nothing starts, the usage log records it. QProcess starts the program from an argument list
  (CreateProcess / posix_spawn semantics, no shell, no MSYS path conversion - that conversion is done only by MSYS
  programs such as Git Bash when they start a native program).
- **Note**: a `claude.cmd` npm shim is Claude Code's own launcher; MidiGenesis builds no shell command line itself.

## R7 Switch value
- **Decision**: on only at exactly `1`; tests needing the off setting unset it in-process for that case (the governance
  check still sees `1` on the test itself).

## R8 Planted tests that hit unregistered loopback ports
- **Decision**: tests that rely on a connection error to an unplanted loopback port register that port; tests that only
  need a failure accept `provider.live_refused` where appropriate. Found by running the provider, CLI, factory, keys and
  spend-safety suites and the product guards.
