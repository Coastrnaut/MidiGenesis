# Quickstart: MG-685

```sh
WS=build/windows-msvc-ninja/Release/midigenesis_ws.exe    # Qt bin folder on PATH
$WS init song-proj                                          # or the catalog {project} recipe
$WS studio provider list --json                             # offline default, mock, replay; local/cloud unavailable
$WS studio provider send --project song-proj --prompt hi --json            # outcome offline, exit 0
$WS studio provider send --project song-proj --provider mock:ok.mock.json --prompt hi --json   # exit 8 (no consent)
$WS studio consent record --project song-proj --scope mock --json          # exit 2 (no --i-agree)
$WS studio consent record --project song-proj --scope mock --i-agree --json
$WS studio provider send --project song-proj --provider mock:ok.mock.json --prompt hi --json   # exit 9 (no budget)
$WS studio budget set --project song-proj --session studio --max-requests 1 --json
$WS studio provider send --project song-proj --provider mock:ok.mock.json --prompt hi --out run.json --json  # exit 0, mock
$WS studio provider send --project song-proj --provider mock:ok.mock.json --prompt hi --json   # exit 9 (exhausted)
```

Validation: `ctest --preset agent-ninja-release -R "^(core\.r6_studio_provider_select|core\.r6_studio_consent_flag|core\.r6_studio_no_fallback|cli\.r6_studio_provider|cli\.r6_studio_provider_state_census)"` (5 tests).
