# Quickstart: MG-2647 part 1

Build `mg_core_tests midigenesis_studio_core`, then:

```
ctest --preset agent-ninja-release -R "^backlog\.r8_37[34]\.|^core\.r6_audit_fields$|^cli\.r6_audit_export$"
```

Expected: `audit_export_identity_check: OK`, including the planted missing-unavailable fault refused.
