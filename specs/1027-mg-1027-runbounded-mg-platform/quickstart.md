# Quickstart: validate MG-1027 (after Sat Dec 12 23:59 EST)

1. Build `agent-ninja-release` through the build token (`-DMODE=try`, -j 8, below-normal).
2. `ctest --preset agent-ninja-release -R "^core\.util_run_bounded_" -j 4 --timeout 900` -> 6/6.
3. Poller regression: `ctest ... -R "^evidence\.(r7_endpoint_poller|.*exec.*|.*bound.*)" -j 4 --timeout 900` -> unchanged.
4. `ctest ... -R "^(governance|docs)\."` -> only the four known round8/integ failures.
5. On Linux/macOS (CI), the same core tests run; the poller's Windows-only parts are skipped as today.
