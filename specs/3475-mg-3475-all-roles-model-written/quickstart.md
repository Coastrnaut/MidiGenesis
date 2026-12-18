# Quickstart: MG-3475

```text
ctest --preset agent-ninja-release -R "^(test_real_validation_role_outcomes|oracle\.q11_planted)$" --timeout 900
```

Expected: both pass; the Q11 planted script prints no difference for the 12 old and the new rule-2 cases.
