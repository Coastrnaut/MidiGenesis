# Quickstart: MG-2121

Build `mg_core_tests` through the build token, then run
`ctest --preset agent-ninja-release -R "^backlog\.cap_0504\.ac01_documented_tie_break_route$|anchor"`.
Expected: `tie_break_route_check: OK` and the existing anchor check unchanged.
