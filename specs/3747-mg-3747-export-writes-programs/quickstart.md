# Quickstart: MG-3747

`ctest --preset agent-ninja-release -R "^cli\.chart_sound_programs$"` writes a planted funk chart with SOUND BASS 33,
SOUND EP 4, SOUND CLAV 7 and checks: the three tracks start with the matching Program Change and no other track has one
(AC-1); without `--sound-programs` none is written and the summary says `programs=0` (AC-2 as decided); a chart without SOUND lines has
its pinned pre-feature hash with and without the flag (AC-3). `mcp.chart_cli_parity` keeps CLI and MCP bytes equal.
