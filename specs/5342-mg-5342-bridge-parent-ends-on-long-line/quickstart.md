# Quickstart: MG-5342

Build `mg_qt_tests` (Release), then:

```text
ctest --preset agent-ninja-release -R "test_cli_bridge_(host|server)|test_cli_tool_loop"
```

Expected: all pass. At the commit "MG-5342 test" test_cli_bridge_host is red in its slot lineOverTheBoundEndsTheBridge: the connection stays, and
in pieces there are two answers. See [contracts/long-line.md](contracts/long-line.md).
