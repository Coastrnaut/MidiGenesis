# Contract: command lines and pass lines after conversion

Only the interpreter and script path change: `${Python3_EXECUTABLE} -I <src>/scripts/<stem>.py ARGS` becomes
`mg_core_tests <stem> ARGS` with the same ARGS in the same order. Properties are unchanged except the guard.

| CTest | Pass condition and properties (unchanged) | Old guard -> new guard |
|---|---|---|
| cli.adherence | `adherence_cli_check: OK`, TIMEOUT 300 | Python3_EXECUTABLE -> none |
| cli.analyze_all_metrics | `analyze_all_check: OK metrics=[0-9]+`, FIXTURES_REQUIRED cli_song | Python3_EXECUTABLE -> none |
| cli.r6_export_report | `r6_export_report_check: OK items=[0-9]+` | Python3_EXECUTABLE -> none |
| cli.option_needs_value, cli.unknown_option | `cli_option_check: OK`, TIMEOUT 600 | Python3_EXECUTABLE -> none |
| cli.r6_version_json | `r6_version_json_check: OK`, TIMEOUT 300, ENVIRONMENT PATH/QT_PLUGIN_PATH (Qt trees), MG_GIT (git found) | Python3_EXECUTABLE -> none |
| cli.generate_profile_metre_<p>_check (3) | `timesig=<metre>`, DEPENDS cli.generate_profile_metre_<p> | Python3_EXECUTABLE -> none (whole block, generate tests included) |
| workspace.album_cli | `album_cli_check: OK`, RUN_SERIAL, ENVIRONMENT PATH/QT_PLUGIN_PATH | Qt block AND Python3_EXECUTABLE -> Qt block |
| workspace.cli_option_needs_value, workspace.cli_option_unknown | `cli_option_check: OK`, TIMEOUT 600, ENVIRONMENT | Qt block AND Python3_EXECUTABLE -> Qt block |
| workspace.ws_compose_cli | `compose_cli_check: OK`, TIMEOUT 600, ENVIRONMENT | MIDIGENESIS_BUILD_QT AND Python3_EXECUTABLE -> MIDIGENESIS_BUILD_QT |

Developer mode kept: `mg_core_tests r6_export_report_check CLI FIXTURE GOLDEN OUT --write-golden` (never run by CTest).
Unchanged and must keep passing: cli.r6_export_report_every_path, cli.r6_journeys (comment line only).
Honesty reasons: `python-checks` loses adherence_cli_check.py, album_cli_check.py, analyze_all_check.py,
cli_option_check.py, compose_cli_check.py, r6_export_report_check.py, r6_version_json_check.py; `midi-info` becomes
`{"id": "midi-info", "match": "cli\\.generate_profile_metre_.*_check", "reason": ...}`.
