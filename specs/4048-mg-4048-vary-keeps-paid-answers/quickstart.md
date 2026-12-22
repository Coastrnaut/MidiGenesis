# Quickstart: MG-4048

1. Build `mg_core_tests` and `test_mg4048_vary_keeps_paid` (Release, agent preset).
2. `ctest --preset agent-ninja-release -R "^backlog\.mg4048\."`:
   - `backlog.mg4048.ac01_answers_kept_core`: seam good, good, failure -> two candidates, requests 3, failure named;
     store failure on the first answer -> one request; seam without onAnswer -> as before.
   - `backlog.mg4048.ac01_vary_keeps_paid_studio`: studio window offscreen, MOCK Claude adapter behind the real chain,
     Vary count 3 answered good, good, overloaded -> two candidates in Approvals, dialog names "2 of 3" and the failure,
     record requests 3; while the third request is in flight the two are already stored; reopening sends nothing.
3. Planted fault: return at the first failure without storing (contextReply holds the answers again) -> both fail.
