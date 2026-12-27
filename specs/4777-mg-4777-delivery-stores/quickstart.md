# Quickstart: MG-4777

```text
cmake --build --preset agent-ninja-release -j 5 --target midigenesis
ctest --preset agent-ninja-release -R "^cli.factory_deliver$" --timeout 900
```

Expected: `cli.factory_deliver: OK`. The test delivers a song, takes away its print, row and event, delivers it again and compares the bytes; then it delivers four songs at the same time.
