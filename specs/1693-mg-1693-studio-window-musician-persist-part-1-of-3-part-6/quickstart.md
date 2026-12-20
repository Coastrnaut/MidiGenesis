# Quickstart: MG-1693

Build `mg_core_tests` (agent-ninja-release), then:

```text
ctest --preset agent-ninja-release -R "^ai\.call_identity(_context_length)?$"
```

Expected: both pass; `ai.call_identity_context_length` prints "context_length_check: OK" with the three route cases and
the schema 1 read. Mock providers only, 0 real sends.
