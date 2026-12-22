# Quickstart: MG-2646

Build `mg_core_tests midigenesis_studio_core` through the build token, then:

```
ctest --preset agent-ninja-release -R "^backlog\.r8_373\.|^core\.r6_audit_fields$|^cli\.r6_audit_export$|model_names"
```

Expected: `audit_export_identity_check: OK` with the planted faults refused; the golden test prints the new sha256.
