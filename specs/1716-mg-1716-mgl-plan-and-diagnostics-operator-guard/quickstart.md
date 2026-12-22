# Quickstart: MG-1716

Build `midigenesis midigenesis_mcp mg_core_tests` with the build token, then:

```sh
ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_0260\.|^core\.r6_mgl_diag_|^governance\.r6_mgl_diag_registry_fresh$"
```

Expected: the three backlog.cap_0260 tests print `backlog.cap_0260.acNN: OK`; the registry and census tests pass on
the regenerated goldens.
