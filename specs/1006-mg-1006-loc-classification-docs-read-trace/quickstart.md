# Quickstart: MG-1006

Prerequisites: configured and built `agent-ninja-release` (through the build token).

1. Self-tests: `mg_repo_check <loc-census|regex-census|dep-graph|read-trace> --self-test` → `... self-test: OK`.
2. Repository runs: `ctest --preset agent-ninja-release -R "^governance\.r8_(loc|regex)_census" -j 4 --timeout 900`.
3. Fixtures: `ctest ... -R "^governance\.r8_(dep_graph|read_trace)_fixture"` (dep-graph needs Ninja on PATH or the
   Ninja build's make program).
4. Outputs land in the build tree (`r8_loc_census/`, `r8_regex_census/`, ...); see contracts/census-tools-cli.md.
