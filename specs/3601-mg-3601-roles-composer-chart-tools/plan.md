# Implementation Plan: chart tools for the composer role (tool-set swap)

**Branch**: `feat/chart-roles-swap` (merged into main at c50d9e9fa; id rename ea218913b and 3ffa3aacc) | **Date**:
2026-12-15 | **Spec**: [spec.md](spec.md)

**Input**: `specs/3601-mg-3601-roles-composer-chart-tools/spec.md` (MG-3601). This plan is written after the change
landed (records step); it describes what was built, not a forecast.

## Summary

`lead_composer` swaps three MGL-era tools (mgl.validate, harmony.progression, arrangement.templates) for six chart
tools: chart.check, chart.read, lane.info, chart.format_preview, chart.from_score and chart.patch (16 entries,
15 in the workspace binding, 11 in the session binding). chart.read and lane.info are new core song tools (Qt-free,
both bindings). The three registry chart tools that name a project are offered "song-bound": the offered schema has no
`project_id` and the role bridge fills it with the bound workspace. chart.patch is admitted as a propose tool and its
staged candidate is recorded as the run's staged proposal. The statistics-only scope withholds the chart-text tools.
Chart text and names reach the role only through the MG-3551 plain treatment. The role table, census, pins and
toolsafety goldens follow. No other role changes and the MCP tools/list is unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC record; GCC, Clang)
**Primary Dependencies**: mg_core song tools (`orchestration/song_tools`), the chart dialect and lanes (MG-3593..3596
chart.check, format_preview, from_score, patch; lanes.h), the role tool tables (`orchestration/roles/role_tools`),
the in-app role bridge (`mcp/tools/role_tools`), MG-3590 kept candidates, MG-3551 plain-text helpers.
**Storage**: none new; chart.patch stages a kept candidate through the existing MG-3596 path.
**Testing**: `test_mcp_role_tools` (`composerChartTools`), `core.role_tools`, `test_composer_role_tools`,
`governance.r6_role_subset_census`, `cli.r6_toolsafety_audit`, `cli.r6_toolsafety_fuzz`, `core.r6_schema_fuzz`,
`ai.content_scope`, `core.r6_propose_only_probe`, `cli.r6_toolsafety_propose_only`, `core.role_toolsets_doc`,
`test_mcp_fuzz`.
**Target Platform**: Windows x64 (record), Linux, macOS.
**Project Type**: library + MCP/in-app bridge.
**Constraints**: Qt-free core, offline, no provider call in tests (FR-007), at most 16 tools per role and 20 strict
tools per request (MG-361, MG-611).
**Scale/Scope**: about 820 lines added across 16 files, about half of them tests and goldens.

## Constitution Check

- Qt-free core (Principle I): chart.read, lane.info and the plain-text helpers live in mg_core song tools. PASS.
- Offline default, no silent fallback: no network or provider path is added; tests use direct or scripted tool calls.
  PASS.
- Propose-only role tools (owner amendment 2026-12-01): chart.patch only stages a kept candidate; Apply stays the
  person's. The propose-only probe shows it (L3). PASS.
- Untrusted text (MG-3551): chart text and names go through the plain treatment (L1). PASS.
- Statistics-only scope (MG-1227): the tools that return or need the notes are withheld. PASS.
- C++ and CMake only. PASS.

## Decisions

1. **Six tools, not five.** chart.check (F1, replacing mgl.validate), chart.read, lane.info, chart.format_preview,
   chart.from_score and chart.patch; the table reaches the cap of 16. arrangement.sections stays.
2. **chart.read and lane.info are core song tools**, not MCP registry tools, so they read the version the role works
   on in both bindings (session snapshot, workspace head) and the MCP tools/list does not change.
3. **Song-bound registry tools.** chart.format_preview, chart.from_score and chart.patch are listed in
   `kSongBoundTools` (src/mcp/tools/role_tools.cpp); the offered strict schema drops `project_id`, the bridge sets it
   to the bound workspace, and they are workspace-only. Every other tool that names a session or project stays
   inadmissible.
4. **chart.patch is a propose tool** (allow-list next to song.propose; capabilities candidate.write plus score.read).
   A staged result is recorded as the run's staged proposal (tool, candidate id, base revision); a refusal is a
   result, not a proposal; it never applies.
5. **Statistics-only withholds** chart.read, chart.format_preview, chart.from_score and chart.patch. chart.check takes
   the model's own text; lane.info returns ranges and counts only.
6. **lane.info kit range is unknown.** No lane has a playable range contract (lanes.h); lane.info reports the voices
   and used range and `kit_range: "unknown"`, which is never a pass (MG-3593 FR-004).

Reader findings, applied after the first review:
- **L1**: `orch::plainChartText` and `orch::plainChartName` (song_tools.h) give chart text and names the MG-3551 plain
  form (comments and fences dropped, one plain redacted line each, SONG title cut like a name, every musical statement
  kept); the bridge applies the same treatment to from_score, format_preview and patch results. Block hashes stay those
  of the kept source.
- **L2**: `roleProjection` supports `parent.child` optionals of a required object, so chart.patch offers
  `scope.placement` and `scope.iteration`; chart.format_preview is offered with no input and its own description.
- **L3**: the propose-only probe stages a `chart_patch` step on a chart song for each role offered chart.patch.
- **L4**: spec notes and FR-008..010.

## Seams

- `include/midigenesis/orchestration/song_tools.h`, `src/orchestration/song_tools.cpp`: chart.read, lane.info,
  plainChartText/plainChartName.
- `include/midigenesis/orchestration/role_tools.h`, `src/orchestration/roles/role_tools.cpp`: the composer table and
  the statistics-only list.
- `include/midigenesis/mcp/role_tools.h`, `src/mcp/tools/role_tools.cpp`: song-bound tools, bridge-filled
  project_id, chart.patch as a propose tool, plain treatment of returned chart text, `roleProjection` parent.child.
- `src/mcp/studio/studio_toolsafety_fuzz.cpp`, `studio_toolsafety_propose.cpp`: schema fuzz without the bridge-filled
  project_id; the chart_patch probe step.
- `tests/ai/scope/content_scope_check.cpp`: content-scope oracle withholds the chart-text tools.
- Generated: `tests/cli/studio/toolsafety/census.golden.json`, `tests/fixtures/pins-manifest.json`, the propose-only
  golden, `tests/resources/generated/engineering/rounds/round4/role-toolsets.md` (from `tools/repo_check/checks/role_toolsets_doc.cpp`).

## Tests

- `test_mcp_role_tools` `composerChartTools`: the composer's workspace tools on a chart song: chart_read, lane_info,
  chart_from_score, chart_format_preview and chart_patch; main unchanged and one staged proposal (SC-002); comments from
  a stranger's file dropped; offered schemas (no project_id, scope.placement/iteration, format_preview without input).
- `core.role_tools` (tests/core_standalone/role_tools_check.cpp) and `test_mcp_role_tools`: `validateRoleToolSets` clean, 16 entries, 15/11 per binding (SC-001).
- `governance.r6_role_subset_census`, `cli.r6_toolsafety_audit`, `core.role_toolsets_doc`: census and generated
  table match (FR-006).
- `cli.r6_toolsafety_fuzz`, `core.r6_schema_fuzz`, `test_mcp_fuzz`: schemas against the registry.
- `ai.content_scope`: statistics-only withholds the chart-text tools (FR-005).
- `core.r6_propose_only_probe`, `cli.r6_toolsafety_propose_only`: 139 steps, 27 staged, 14 approvals, no violations
  (FR-010).
- `ctest --preset agent-ninja-product` on the branch; MCP catalogs and tools/list goldens unchanged.

## Complexity Tracking

None.
