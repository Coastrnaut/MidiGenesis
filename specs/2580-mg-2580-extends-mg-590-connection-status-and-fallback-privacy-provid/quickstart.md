# Quickstart: MG-2580

Build `mg_core_tests mg_studio_tests` through the build token, then:

```
ctest --preset agent-ninja-release -R "^backlog\.r8_307\.|^test_connection_timeout_status$|^test_ai_connection_wiring$|connection_status|local_request_status"
```

Expected: `connection_timeout_check: OK` (with the planted MG-590 mapping refused) and the studio test passing with an
unchanged send count after Retry.
