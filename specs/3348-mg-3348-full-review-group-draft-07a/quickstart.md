# Quickstart: MG-3348

```
ctest --preset agent-ninja-release -R "^(core\.screen_alerts|cli\.r6_studio_screen|cli\.screen_(shared_run|passage)|governance\.(interface_index|r6_test_honesty))$"
```

Expected: core.screen_alerts builds alerts for a song screened against itself and a copy, rejects 5 planted
incomplete alerts and a bad stage; cli.r6_studio_screen checks the `--alerts` result on the fixture and that the default
output still equals golden_screen.json.

## Results

(filled in after the run)
