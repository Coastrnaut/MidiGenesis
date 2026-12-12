# Contract: band scope

report.json: every target has `"scope": "whole_piece" | "as_stated"`; top level `"scopeWarnings": [{"metric", "origin", "scope", "role"}]` (empty list when none).

report.md targets table: `| Metric | Band (normalized) | Weight | Origin | Scope |` with `scope=whole_piece` or `scope=as_stated`;
after the table, one line per warning:

`Warning: `harmony.chord_tone_ratio` uses a whole-piece band (calibrated:common_practice, scope=whole_piece) on single-role material (bass); the band was measured on whole pieces, not on one bass track.`

`lab_tool band-scope ROOT`: `lab band-scope: c01 lead, c02 bass, c03 drums warned; c04 and whole song silent; 2 planted defects detected` (exit 0), else the defect (exit 1).
