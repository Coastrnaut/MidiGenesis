# Quickstart: instrument range bounds and role mapping

1. Build `mg_core_tests` and `midigenesis` through the build token.
2. `ctest --preset agent-ninja-release -R "^(analysis\.range_bounds_program|cli\.target_lanes)$"`.
3. Guards: `ctest -R "^analysis\.fault_|^cli\.fault_check$|^cli\.target_"`; any moved golden is versioned in spec Readers.
4. Census: `midigenesis target lanes <v1 song.mid> --rules <locked rnb> --json` over the 165 v1 parents (read only),
   aggregated to counts in the combined §9 report; the v1 165 before/after CHART is in the same report (AC-3).
