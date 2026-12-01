# Quickstart: MG-496 validation

Offline; mocks only.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_provider_integration_gate" -V -j 16
ctest --preset windows-msvc-release -R "provider|consent|budget|tool_loop|role_tools|resume_routing|retry_policy|failover|audit" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "resume_routing|retry_policy|failover|role_tools" -j 16
```

Expected: every slot passes; the `-V` log contains `provider_gate_report:` with network deltas 0, all exchanges mock
and `"real_smoke":"owner_pending"`.

Optional real smoke (NOT performed; needs the owner's explicit approval of consent and spend): run the MG-181 smoke
tool against the configured Claude key or LM Studio with qwen/qwen3.8-27b and record actual network evidence separately.
