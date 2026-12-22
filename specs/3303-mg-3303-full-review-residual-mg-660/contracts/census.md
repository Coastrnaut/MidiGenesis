# Contract: governance.network_census

`cmake -DROOT=<source tree> [-DMODE=check|plant_file|plant_policy] -DWORK=<temp dir> -P tests/governance/network_census/network_census.cmake`

- MODE=check (default): prints `network_census: <k> hits in 2 allowed files; managers <n>, manual policy <n>` and
  `network_census: OK`; on a defect prints `network_census: defect <file>:<line> <token>` or
  `network_census: defect managers <n> manual policy <m>` and fails (FATAL_ERROR).
- MODE=plant_file: copies the tree's `src/qt/*.cpp` and `include` subset into WORK, adds `src/gui/planted_net.cpp` with
  a `QTcpSocket`, runs the check, and passes only when the check reports that file (`network_census: planted caught`).
- MODE=plant_policy: same, with the manual-policy line removed from the copy of `src/qt/llm.cpp`.

## Qt test backlog.r8_660.redirect_relay_all_paths

`mg_qt_tests test_transport_redirect_paths`: slots `redirectRefusedOnEveryPath`, `relayRefusedOnEveryPath`.
