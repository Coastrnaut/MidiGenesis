# Quickstart: MG-4009

1. Open a project over MCP and call `score.screen` with a phrase of its lead, given in 480 ticks: `run_hit` true.
2. Double all ticks and add `"ppq": 960`: the same outcome, run and bars.
3. Leave the field out with the doubled ticks: the report says `ppq_source: assumed`.
4. Core only until MG-4007: the same with all tracks together, and 8 eighth notes in 960 ticks with their grid, which are no hit there.
5. Send `"ppq": 0`: refused with the label.

Tests: `ctest -R "screen_reference_ppq|screen_ppq|r6_screen|r6_mcp|album_dup"`.
