# Quickstart: MG-1329

Build Release (agent presets), then:

```
ctest --preset agent-ninja-release -R "^(backlog\.cap_0043\.|core\.r6_pin_model|core\.r6_audit_fields|core\.claude_connect|evidence\.r7_sha256_lane_files)"
```

Expected: every test passes. All tests use a scripted mock provider, a planted in-memory credential store holding a key
generated at run time (marked FAKE), a planted loopback stand-in (AC-2) and planted scratch git repositories (AC-3/4);
no provider is contacted and nothing outside the build tree is read.

Manual: `mg_evidence secret-sweep --repo . --rev HEAD` on a checkout prints the three counts and `clean`.
