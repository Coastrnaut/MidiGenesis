# Outside converge: MG-3845

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome gaps (6)

Library: `searchTheme(song, theme, options, reportVersion)` src/analysis/theme_search.cpp:87-101,
`themeFragmentMinimumV2` :82, v2 JSON `themeSearchReportJson` :103-147 (schema v2 :139, `changes` :142-145).
Entry-point search: no file under src/ or include/ other than theme_search.{h,cpp} calls `searchTheme` or
`themeSearchReportJson` (no CLI command, MCP tool or studio action). The spec's Assumptions say so on purpose
("No CLI or MCP command emits the theme report today"). Gate test: `core.mg3845_theme_fragment_minimum`
(tests/generators/CMakeLists.txt:655-659, source tests/core_standalone/theme_fragment_minimum_check.cpp).

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 v2 minimum max(3, ceil(3n/4)), cap n-1, >= caller | not reached: only test caller theme_fragment_minimum_check.cpp:198-217 -> theme_search.cpp:87 -> :94 -> :82 | core.mg3845_theme_fragment_minimum; tier_gate; Passed | `min_fragment_notes` 4 for 5 notes; checked (check.cpp:216-217) | yes (no entry point) |
| FR-002 schema v2 + named change | not reached: test only -> theme_search.cpp:103, :139-145 | core.mg3845_theme_fragment_minimum; tier_gate; Passed | "midigenesis.theme_search_report.v2"; "MG-3845: fragments need at least 4 of 5 theme notes (version 1: 2)"; checked (check.cpp:220) | yes (no entry point) |
| FR-003 v1 and MG-680 byte-identical, v1 default | not reached: test only -> theme_search.cpp:89 -> :57 (v1 path) | core.mg3845_theme_fragment_minimum (v1 sha256 kV1ReportSha256, check.cpp:22, :185); core.theme_search.returns_and_distractors; core.theme_search.transforms_and_roles; all tier_gate; Passed | v1 JSON has no v2 keys; checked (check.cpp:186-189) | yes (no entry point) |
| FR-004 check shows 0 distractor hits, planted + returns found, 2 bad runs rejected | n/a (test obligation only) evidence check.cpp:198-206, :230-245 | core.mg3845_theme_fragment_minimum; tier_gate; Passed | "development.bad_version" for unknown version; checked (check.cpp:227) | no |
| SC-001 0 hits in 6 of 6 distractors (v2) | not reached (library only) | core.mg3845_theme_fragment_minimum; tier_gate; Passed | oracle "distractor <name> hit as ..." (check.cpp:136) | yes (no entry point) |
| SC-002 2/2 planted + 3/3 returns (v2) | not reached (library only) | core.mg3845_theme_fragment_minimum; tier_gate; Passed | "missing planted ... fragment" (check.cpp:141) | yes (no entry point) |
| SC-003 v1 report unchanged; 2/2 bad runs rejected | not reached (library only) | core.mg3845_theme_fragment_minimum; tier_gate; Passed | v1 hash check.cpp:185; bad runs check.cpp:242-243 | yes (no entry point) |
| SC-004 named checks pass | n/a (process) | core.mg3845_theme_fragment_minimum, core.theme_search.returns_and_distractors, core.theme_search.transforms_and_roles; tier_gate; all Passed | - | no |

## Gaps

- The theme report (v1 and v2) has no product caller: no CLI command, MCP tool or studio action calls `searchTheme`
  or `themeSearchReportJson`. Every behaviour row is reached only from the check. The spec scopes this on purpose
  (Assumptions), so the code matches the spec; exposing the report would be a new public contract and needs its own
  MG id under the working rule. No Convergence phase appended to tasks.md for this reason.
- Code against spec: no other gap found; formula, schema, change entry, v1 path and bad-version refusal match.
