# Quickstart: MG-485 validation

Prerequisites: Release configure/build (`cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release -j 16`).

1. Concurrency and accounting (in-memory, Qt-free):
   `ctest --preset windows-msvc-release -R "core.provider_budget_standalone"` - expect `provider_budget_check: OK`;
   8 threads x 4N reservations admit exactly N.
2. Restart and recovery on real files:
   `ctest --preset windows-msvc-release -R "test_provider_budget_sqlite"` - reopen keeps totals; interrupted attempts
   become uncertain; two store handles cannot overspend; a version-1 workspace upgrades to version 2.
3. Schema pins and oracles: `ctest --preset windows-msvc-release -R "workspace_schema|workspace_sqlite"`.
4. Factory layer: `ctest --preset windows-msvc-release -R "test_provider_factory"` - refusal leaves the mock adapter
   uncalled.
5. Core-only: `cmake --preset windows-msvc-core`, `cmake --build --preset windows-msvc-core-debug -j 16`,
   `ctest --preset windows-msvc-core-debug -R provider_budget`.

No real provider is contacted in any step (mock adapters only).
