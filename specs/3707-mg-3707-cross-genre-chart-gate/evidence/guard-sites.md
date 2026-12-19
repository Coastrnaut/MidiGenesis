# MG-3707 guard sites (T005)

Every caller that resolves a weight profile by name, 2026-12-18 (branch feat/mg-3706-3707-cross-genre-chart). A range
profile resolves only through `weightProfileFor` (strict: the latest lock, else `range.not_gated`,
`range.agreement_failed`, `range.candidate_not_target` or `range.genre_ineligible`) or `scoringProfileFor` (reporting
only). There is no override flag, variable or fallback (decisions 243/244).

| Site | Use | Resolution | Range profile |
|---|---|---|---|
| src/analysis/chart_analysis.cpp `analyzeChartWith` | strict for suggest, morph, MCP inspect; reporting for `studio chart analyze` | weightProfileFor / scoringProfileFor | refused / reported |
| src/analysis/chart_headroom.cpp | target (room to raise) | weightProfileFor | refused (exit 7) |
| src/analysis/genre_selection.cpp | target (factory genre table) | weightProfileFor | refused |
| src/analysis/profile_calibration.cpp | fixed `industrial` | weightProfileFor | n/a |
| src/cli/main.cpp `analyze` | reporting | scoringProfileFor | reported |
| src/cli/studio/studio_album_export.cpp | ranking by a profile | weightProfileFor | refused |
| src/cli/suggest.cpp (single, batch, score-batch) | target | weightProfileFor + "Range profiles unsupported" | refused (exit 5) |
| src/evolution/campaign.cpp (validate, run) | target | weightProfileFor, range.* passed through | refused |
| src/evolution/staged_campaign.cpp | target | weightProfileFor, range.* passed through | refused |
| src/export/package.cpp | preset profile of a song | weightProfileFor (preset names only) | never a range name |
| src/gui/mainwindow.cpp, src/gui/panels.cpp | preset profile | weightProfileFor (preset names only) | never a range name |
| src/mcp | no weight profile by name; inspect goes through strict `analyzeChart` | - | refused |

Tests: analysis.range_profile_paths (headroom, campaign, staged campaign, strict vs reporting chart analysis,
weightProfileFor), analysis.range_profile_guard, analysis.range_gate_* (lock states), cli.range (suggest single, batch,
score-batch; headroom; chart analyze --profile).
