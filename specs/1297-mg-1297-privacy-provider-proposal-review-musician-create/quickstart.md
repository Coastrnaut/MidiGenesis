# Quickstart: MG-1297

Build `mg_core_tests`, then `ctest --preset agent-ninja-release -R "backlog\.cap_0011\."`. Expected: pass; the check
prints the independent counts (dispatch records +0, mock calls +0 for the product path; +1/+1 for the plant).

## Result (2026-12-19, slot-7, Release, agent-ninja preset)

| Test | Result | Time |
|------|--------|------|
| backlog.cap_0011.ac01_revise_failed_proposal_no_dispatch | Passed | 0.03 s |
| core.revision_request (MG-505, old records) | Passed | 0.06 s |

Output: "revise: dispatch records +0, mock calls +0"; "plant: dispatch records +1, mock calls +1". Saved, uncertain
and stored requests are refused with orch.revision.not_failed and nothing written or sent.
