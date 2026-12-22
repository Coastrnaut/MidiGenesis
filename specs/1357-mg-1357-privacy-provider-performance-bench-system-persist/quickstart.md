# Quickstart: MG-1357

From the slot root:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target test_provider_transport_timing test_provider_latency mg_core_tests mg_repo_check
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_007[01]\.ac01_|core\.provider_ops|docs\.audit_fields)"
```

Expected: all eight cases of [the contract](contracts/transport-timing.md) pass; the MG-1356 test still passes;
`docs.audit_fields` and `core.provider_ops` pass with the two new optional fields.
