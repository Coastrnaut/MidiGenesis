# Quickstart: tool-call budget and loop-limit probes (MG-704)

1. `build/windows-msvc-ninja/Release/midigenesis_ws.exe studio toolsafety limits --json` (Qt bin folder on PATH): exit 0, 13 runs, `summary.false_trip_rate` 0, `pass` true.
2. `ctest --preset agent-ninja-release -R "^(core\.r6_limit_probe|cli\.r6_toolsafety_limits)"`: 2/2 pass.
3. The planted off-by-one is exercised inside `core.r6_limit_probe` (never_ends and repeat_call fail with limit.exceeded).
