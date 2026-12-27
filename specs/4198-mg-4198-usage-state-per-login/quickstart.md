# Quickstart: Usage state per login

Build (agent tree, through the build token): targets `mg_qt_tests`, `mg_core_tests`, `midigenesis_ws`,
`fake_claude_cli`. Run offscreen through the test token:

`ctest --preset agent-ninja-release -R "^(test_claude_cli_usage_reader|core\.cli_usage_reader|cli\.factory_(auto_usage|reset_wait))$"`

Expected: the new slots `twoLoginsKeepTheirOwnState`, `previousFileTakenOver`, `unreadableStateStopsReads` and
`sixtyLanesWhileAnotherLoginReads` pass with the existing slots. Research's a6.py (cases 5a-5c, copied, stand-in only)
on a drop gives 0 readings and 0 songs in 5c.
