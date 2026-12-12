# Quickstart: MG-1230

Build (slot root, via the build token):
`cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release & call exit %^errorlevel%"`

Run:
`ctest --preset agent-ninja-release -R "core\.(r8_rank_weak_dominance|r6_chebyshev|r6_unknown_policy|r6_objective_conflict)$" --timeout 900`

Expected:
- `core.r8_rank_weak_dominance` prints `chebyshev: A first`, `sweep: A ahead in 5/5 vectors, B wins 0`, the non-dominated
  pool order `C, D`, and `planted failures detected: 3/3`, then `r8_rank_weak_dominance_check: OK`.
- The three MG-647 checks pass unchanged.
