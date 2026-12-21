# Quickstart: MG-1734

Build: `cmake --build --preset agent-ninja-release --target mg_repo_check mg_package_standin`
Run: `ctest --preset agent-ninja-release -R "^backlog\.cap_0270\.ac05_packaged_start_smoke$"`
Expected: passes; the output shows the plan lines, `zip launch: exit 0`, the two planted failures reported, and
`packaged start smoke: OK`.
Negative check (by hand): remove the studio line from the plan (or make the driver expect a missing program) and the
test fails with a FAIL line.
