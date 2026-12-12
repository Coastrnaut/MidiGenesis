# Quickstart (MG-1260)

Build: `cmake --build --preset agent-ninja-release -j 8` (build token, below normal).

Run: `ctest --preset agent-ninja-release -R "^core\.studio_budget_refused_proposals$|provider|proposals|role" -j 8 --timeout 900`

Expected: `studio_budget_refused_proposals_check: OK`: a mock role run with reported usage under a session stages a
proposal; main moves; accept with the old base is refused `ws.service.stale`; budget show lists that proposal with its
tokens and 0 USD as a refused-proposal line and total; after accepting with the fresh base the line disappears;
`--session` naming a missing session exits 9 with nothing sent.
