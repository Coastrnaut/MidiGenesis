# Quickstart: MG-1331

Through the test token:

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0045\.ac0[12]_.*|core\.r6_pin_model|core\.r6_audit_fields|backlog\.cap_0043\.ac01_apply_key_ring_connect|cli\.studio_critique\.local_qwen|cli\.studio_critique_s5a_loopback|core\.studio_critique_local_qwen)$" -j 8
```

Expected: all pass; part B's registration exists only once MG-1329 is built.
