# Quickstart

1. Build mg_core_tests and midigenesis through the build token.
2. `ctest --preset agent-ninja-release -R "^(analysis\.gate_not_measured_refuses|analysis\.fault_hook_measured|cli\.fault_check|cli\.occurrences_join_position)$"`.
3. The combined §9 rerun reports the count per `<gate>_not_measured` and the v1 165 before/after.
