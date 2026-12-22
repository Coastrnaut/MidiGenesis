# Quickstart: MG-3348

```
ctest --preset agent-ninja-release -R "^(core\.screen_alerts|cli\.r6_studio_screen|cli\.screen_(shared_run|passage)|governance\.(interface_index|r6_test_honesty))$"
```

Expected: core.screen_alerts builds alerts for a song screened against itself and a copy, rejects 5 planted
incomplete alerts and a bad stage; cli.r6_studio_screen checks the `--alerts` result on the fixture and that the default
output still equals golden_screen.json.

## Results


2026-12-21, slot 7, build/windows-msvc-ninja Release: all pass in one targeted run (32 tests, 0 failed apart from governance.interface_index before the index regeneration, see the last id). core.screen_alerts (2 alerts; 6 planted incomplete alerts refused with their codes; bad stage and non-report refused),
cli.r6_studio_screen (--alerts block; default output still equals golden_screen.json), cli.screen_*, core.r6_screen, mcp.r6_screen.
