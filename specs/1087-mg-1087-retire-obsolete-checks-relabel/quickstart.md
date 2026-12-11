# Quickstart: MG-1087

Build mg_repo_check (build token), then through the test token:

```
ctest --preset agent-ninja-release -R "^governance\.(r8_retirement|r6_test_lists_per_area)" -j 8 --timeout 900
```

Expected: `governance.r8_retirement` prints `retirement: OK (0 retired, 0 relabelled, 0 historical paths absent)`;
`governance.r8_retirement_selftest` prints `retirement self-test: OK`; `governance.r8_retirement_tl009` ends
`retirement_tl009.cmake: all <n> cases ok`; `governance.r6_test_lists_per_area` unchanged.

A real retirement (X06 and later, with research/owner disposition): move the test's disposition row to a retired row
with its replacement and approval, unregister the test, remove references from presets/gates, run the policy and
the gate.
