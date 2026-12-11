# Quickstart: MG-1210

After a Release build (build token):

```text
ctest --preset agent-ninja-release -R "^test_cli_bridge_server$" --timeout 900
```

Expected: list equals the parent's definitions byte for byte; bridged and in-process answers equal; unlisted tool and
other methods refused; a closed pipe ends the bridge with an error answer.
