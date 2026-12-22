# Quickstart: MG-1953

Build `mg_core_tests midigenesis_mcp` (agent-ninja-release, through the build token), then:

    ctest --preset agent-ninja-release -R "^(backlog\.cap_0404|mcp\.exit_on_closed_stdout|ai\.plan_loop_stops_on_valid)"

Expected: the passing tests print `... : OK`; each planted variant prints the oracle's FAIL line and is registered to
pass only on that line.
