# Quickstart: MG-139
1. `ctest --preset windows-msvc-debug -R "test_netpolicy|test_llm_client|test_studio"` → pass.
2. Offline zero-connection: test_netpolicy starts a QTcpServer on 127.0.0.1 and asserts 0 pending connections after a provider request in default settings.
3. Endpoint table: ≥ 12 accept/refuse cases with reason codes (see spec US3).
