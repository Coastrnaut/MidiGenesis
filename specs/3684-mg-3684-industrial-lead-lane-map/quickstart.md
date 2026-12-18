# Quickstart: MG-3684

Prerequisites: a Release build in build/windows-msvc-ninja/Release (agent-ninja-release preset).

1. Reader and lookup: `ctest --preset agent-ninja-release -R "analysis.lead_map"` passes (planted maps, embedded map
   has 200 rows, 196 LEAD, 4 unknown, sha256 equals the manifest row).
2. CLI: `ctest --preset agent-ninja-release -R "cli.chart_lead_title"` passes: a synthetic industrial chart analyzed
   with `--lead-title 001` equals the `--lead-lane LEAD` report plus `lead_map` (state mapped); `--lead-title 009`
   gives state unknown and unknown melody terms; 999 absent; funk and title+lane refused (exit 2).
3. accept.py: `python -I scripts/experiments/review/tests/accept_test.py` lead-map cases pass (mapped, unknown,
   absent, stale, funk).
4. Local check on Music's charts (private, not committed): every mapped title's `--lead-title` report equals its
   `--lead-lane LEAD` report.
