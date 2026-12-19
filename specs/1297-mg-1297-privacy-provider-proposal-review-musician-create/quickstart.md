# Quickstart: MG-1297

Build `mg_core_tests`, then `ctest --preset agent-ninja-release -R "backlog\.cap_0011\."`. Expected: pass; the check
prints the independent counts (dispatch records +0, mock calls +0 for the product path; +1/+1 for the plant).
