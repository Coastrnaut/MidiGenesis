# Quickstart: validate MG-647

Prerequisite: the slot's Release tree is configured (`cmake --preset windows-msvc`).

```bash
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(core\.r6_objective_conflict|core\.r6_chebyshev|core\.r6_unknown_policy)"   # Total Tests: 3
R6RX='^^(core\.r6_objective_conflict^|core\.r6_chebyshev^|core\.r6_unknown_policy)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -R "ranking|melody_guards|mcp_evolution" -j 8   # existing suites stay green
```

Expected: each check prints its vectors and `<program>: OK`; see [contracts/ranking-api.md](contracts/ranking-api.md) for the report shape. Core-release preset: built and tested by the lead's gate (B6).
