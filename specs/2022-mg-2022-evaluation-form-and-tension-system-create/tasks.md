# Tasks: MG-2022 extension network isolation

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/no-network-launch.md](contracts/no-network-launch.md)
**Tests**: requested by the acceptance (`platform.extension_isolation`).

## Phase 1: Setup

- [X] T001 Select one no-network implementation per platform in src/CMakeLists.txt (Linux net_isolation_linux.cpp, macOS net_isolation_macos.cpp, others net_isolation_none.cpp)

## Phase 2: Foundational

- [X] T002 Declare NoNetworkLaunch, noNetworkLaunch and denyNetworkInThisProcess in include/midigenesis/core/net_isolation.h

## Phase 3: User Story 1 - an enabled extension has no network (P1)

- [X] T003 [P] [US1] Linux seccomp filter (no_new_privs; socket refused except AF_UNIX; io_uring_setup refused; x32 refused; foreign arch killed) in src/platform/net_isolation_linux.cpp
- [X] T004 [P] [US1] macOS sandbox-exec wrapper with profile "(version 1)(allow default)(deny network*)" in src/platform/net_isolation_macos.cpp
- [X] T005 [P] [US1] Not supported / not required in src/platform/net_isolation_none.cpp
- [X] T006 [US1] WorkerLimits::noNetwork, WorkerInfo::networkIsolated; WorkerHost::start applies the launch (child modifier on Linux) in include/midigenesis/qt/worker.h and src/qt/worker.cpp
- [X] T007 [US1] ExtensionHost::enable asks for noNetwork; networkIsolated(id) in include/midigenesis/qt/extensions.h and src/qt/extensions.cpp
- [X] T008 [US1] Probe extension (UDP socket bound to loopback for IPv4 and IPv6, Unix socket) in tests/tools/net_probe_extension.cpp
- [X] T009 [US1] Test: enable the probe, generate, IPv4/IPv6 refused and isolated on Linux/macOS; skip with "not isolated" on Windows, in tests/qt/extension_isolation_check.cpp; register platform.extension_isolation in tests/qt/CMakeLists.txt

## Phase 4: User Story 2 - no isolation, no extension (P1)

- [X] T010 [US2] MG_TEST_NET_ISOLATION=unavailable makes the Linux/macOS seam report unavailable; WorkerHost refuses with worker.isolation; tested in the same case of tests/qt/extension_isolation_check.cpp

## Phase 5: Polish

- [X] T011 Build the Qt test and probe on Windows and run platform.extension_isolation (skip path) plus test_extensions; compile the Linux seam and probe with g++ in WSL (-fsyntax-only); Linux/macOS run on their CI

## Dependencies

T001, T002 → T003..T005 → T006 → T007 → T008 → T009 → T010 → T011.
