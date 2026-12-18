# Quickstart: MG-3675 drills

Build Release, then through the test token:

```text
ctest --preset agent-ninja-release -R "^(core\.factory_(run|watch|drills)|cli\.factory_cli_route|core\.cli_send_guard)$"
```

Expected: every drill prints its name and `factory_drills_check: OK`; zero real calls (fake claude by absolute path,
mock route).
