# Feature Specification: chart tools for the composer role (tool-set swap)

**Feature Branch**: `feat/chart-roles-swap`

**Created**: 2026-12-15

**Status**: Draft

**Ledger**: MG-TBD-roles. The lead allocates the id at record time; the folder is renamed to `NNN-mg-NNN-...` then.

**Input**: Lead brief (owner decision 99, design v2 on `steer/codex`, PM 2026-12-14 17:21 EST: "The composer role swap:
chart tools in (excerpt and readback merged into one chart_read); mgl.validate, harmony.progression and
arrangement.templates out. No benefit is claimed until measured."). Research proposal: research/paper c18a8bcfd
`docs/lab/research-review-audit/mgchart-ai-tools-proposal.md` (F1-F7).

## Context

The in-app composer role (`lead_composer`) is offered a curated per-role subset of the musical tools (MG-361, MG-611;
owner amendment 2026-12-01: read, analyze or propose only, at most 16 per role, at most 20 strict tools per request).
The chart tools exist in the MCP registry (chart.check MG-3593, chart.format_preview MG-3594, chart.from_score MG-3595,
chart.patch MG-3596) but no role is offered them (`roles: []` in the role subset census). Design v2 asks for six chart
tools for the composer, with chart excerpt and chart readback merged into one `chart_read`, and a `lane_info` read.
E5 found no gain from giving later roles more tools, so the chart tools replace three MGL-era tools instead of being
added on top.

## Clarifications

### Session 2026-12-15 (lead decisions under the overnight standing authorization, reversible)

- Q: Five chart tools (the brief's list) or six (design v2 and the PM's count, "13 - 3 + 6 = 16")? → A: Six:
  chart.check, chart.read, lane.info, chart.format_preview, chart.from_score, chart.patch. chart.check is the F1 tool
  that replaces mgl.validate; the table reaches exactly the cap of 16. arrangement.sections stays ("stays if it fits").
- Q: Where do chart_read and lane_info live? → A: As core song tools (Qt-free, `orchestration/song_tools`), so they
  read the version the role works on in both bindings (composer session snapshot and MCP song workspace head), like
  song.summary. They are not added to the MCP registry, so the MCP tools/list does not change.
- Q: How are the registry chart tools that name a project (`project_id`) offered without letting the model choose
  the project? → A: chart.format_preview, chart.from_score and chart.patch are "song-bound": their `project_id` names
  the song workspace the role bridge binds. The offered schema leaves `project_id` out and the bridge fills it with
  the bound workspace's id. They are offered in the workspace binding only. Every other tool that names a session or
  project stays inadmissible.
- Q: chart.patch is a candidate write that also reads the score. → A: It is admitted as a propose tool (allow-list
  next to song.propose; capabilities candidate.write plus score.read). It stages one kept candidate (MG-3590) and never
  applies; a staged patch is recorded as the run's staged proposal; a refused patch is a result, not a proposal.
- Q: Statistics-only scope (MG-1227)? → A: chart.read, chart.format_preview, chart.from_score and chart.patch return or
  need the chart text (the notes), so the statistics-only scope withholds them. chart.check takes text the model
  writes; lane.info returns ranges and counts only.
- Q: Kit limits in lane.info? → A: No lane exposes a playable range or articulation contract today (lanes.h). lane.info
  reports the dialect's voices and the pitch range the song uses and says the kit range is unknown; unknown is never a
  pass (MG-3593 FR-004).

### Session 2026-12-15, reader findings (L1-L4)

- Q: Does MG-3551's untrusted-text rule apply to chart text? → A: Yes. A chart may come from someone else's file. Names
  (sections, patterns, lanes) in results and errors are plain names (one line, redacted, at most 200 bytes). Chart
  text keeps every musical statement, because the model must see the notes, but goes through the plain-line treatment
  (`orch::plainChartText`): comments and comment-only lines (the builder's cut: `//`, `;`, `# `) and code fences are
  dropped, each remaining line is one plain line with secrets and personal terms redacted, and the SONG title line is
  cut like a name. chart.read's excerpt uses it; the bridge applies the same treatment to what chart.from_score,
  chart.format_preview and chart.patch return to a role (text and diffs line by line; names, messages and fragments as
  one plain line). Block hashes stay those of the kept source, so chart.patch still matches; a patch that replaces a
  block drops that block's comments.
- Q: chart.patch's pass scope and chart.format_preview's input? → A: The role is offered `scope.placement` and
  `scope.iteration` (an optional property of a required object, `parent.child` in the role table). chart.format_preview
  is offered with no input (it previews the bound song's chart) and the role sees a description without project_id or
  inline text.
- Q: How is chart.patch shown to stage rather than refuse? → A: The propose-only probe adds a benign `chart_patch` step
  for every role offered chart.patch, on a chart song: one staged proposal, an open kept candidate, main unchanged
  until the person's Apply.

## User Scenarios & Testing

### User Story 1 - The composer reads and checks a chart song (P1)

Given a chart song in a workspace, when a provider runs the composer role with tools, then it is offered chart_read,
lane_info, chart_check, chart_format_preview and chart_from_score, can read one section as chart text with a per-lane
readback, read each lane's code, kind, voices and used range, and check a block it wrote, without any tool choosing a
project or a path.

### User Story 2 - The composer proposes a block patch (P1)

Given the same song, when the composer calls chart_patch with a block from chart_read, then the patch is staged as one
kept candidate for the person to apply; the main branch is unchanged and the run lists the staged proposal.

### User Story 3 - The tool set stays inside its limits (P1)

Given the role table, when it is validated against the in-app registry, then the composer lists 16 tools, at most 20
strict tools per binding, within the optional and union parameter budgets, and the census and generated role table
show the new set; no other role changes.

## Requirements

- **FR-001**: `lead_composer` lists song.summary, song.sections, song.plan, song.metrics, arrangement.sections,
  guide.read, chart.check, chart.read, lane.info, chart.format_preview, chart.from_score, chart.patch,
  song.check_draft, song.propose_change, song.read and song.propose (16). mgl.validate, harmony.progression and
  arrangement.templates are removed from it; other roles are unchanged.
- **FR-002**: Song tool `chart.read` (read, both bindings), input `{section}` (a section name of the chart, or "" for
  the whole song): the dialect, source SHA-256, the excerpt (the section's SECTION block and the PAT blocks it uses,
  or the whole source), each excerpted block's kind, name and SHA-256, and a readback per lane over the section's
  bars: lane id, name, notes, bars with notes of bars, velocity low/mean/high, mean length in ticks, pitch low/high,
  locked notes and lane lock; plus swing, tempo, metre and bars. Excerpts longer than 24000 bytes are cut and
  flagged. A version that is not a chart song gives `orch.songtool.chart` with the reason.
- **FR-003**: Song tool `lane.info` (read, both bindings), input `{lane}` (a lane code, track name or `id:<n>`, or ""
  for every lane): per lane the stable id, name, chart lane code and kind, MIDI channel and program, lock, notes, the
  used pitch range, the voices the dialect plays on it (drum names for drum lanes) and `kit_range: "unknown"`.
- **FR-004**: The role bridge admits chart.format_preview, chart.from_score and chart.patch as song-bound tools: the
  offered strict schema has no `project_id`, the bridge sets it to the bound workspace, and they are workspace-only.
  chart.patch is a propose tool; a staged result is recorded as a staged proposal (tool, candidate id, base revision).
- **FR-005**: The statistics-only scope withholds chart.read, chart.format_preview, chart.from_score and chart.patch.
- **FR-006**: The role subset census, the generated role tool-set table and the MCP tools/list goldens are
  regenerated in the same commit as the registration.
- **FR-007**: No live provider call; tests use scripted or direct tool calls only.
- **FR-008**: Chart text and names reach the role only through the MG-3551 plain treatment (Clarifications, L1).
- **FR-009**: chart.patch offers scope.placement and scope.iteration; chart.format_preview takes no input (L2).
- **FR-010**: The propose-only probe stages a chart patch on a chart song for each role offered chart.patch (L3).

## Success Criteria

- **SC-001**: `validateRoleToolSets` reports no issue; the composer has 16 entries (15 workspace / 11 session).
- **SC-002**: A unit case builds the composer's workspace tools on a chart song, calls chart_read, lane_info,
  chart_from_score, chart_format_preview and chart_patch, and finds the main branch unchanged and one staged proposal.
- **SC-003**: The MCP, role, census, toolsafety and product tests pass.

## Out of scope

Measured benefit (none is claimed until measured, E5); kit range manifests for lane.info; chart tools for other roles.
