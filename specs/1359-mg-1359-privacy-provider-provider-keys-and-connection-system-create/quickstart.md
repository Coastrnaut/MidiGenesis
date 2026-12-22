# Quickstart: MG-1359

```
ctest --preset agent-ninja-release -R "^(backlog\.cap_0073\.ac01_route_free_text_request_local_model_|test_ai_connection_e2e|gui\.r6_connect_.*)$"
```

Expected: the new backlog test passes (local default, request to loopback only, 0 Claude calls, announced offline fallback,
stored Claude choice unchanged); the existing journey tests pass unchanged. No real model is contacted.
