# Data model: MG-201

## Session steps (scripted host)

| Era | Step | Oracle |
|---|---|---|
| 2025-11-25 | initialize, notifications/initialized, tools/list, resources/read (MGL guide) | negotiated 2025-11-25; required tools listed |
| 2025-11-25 | workspace.open_session, list_projects, open_project | study.mgl listed and opened |
| 2025-11-25 | score.summary, evaluate.metrics | tracks BASS and LEAD; >= 100 metrics |
| 2025-11-25 | harmony.progression (compose an idea) | non-empty steps |
| 2025-11-25 | generator.apply (LEAD bars 1-4) | candidate 1 |
| 2025-11-25 | evaluate.compare (project vs candidate 1) | rows present |
| 2025-11-25 | edit.apply on candidate 1 (BASS +2) | candidate 2, base revision = candidate 1 revision, project unchanged |
| 2025-11-25 | score.summary (candidate 2), export.midi (candidate 2) | revision matches; MThd; SHA-256 matches; not written to disk |
| 2025-11-25 | workspace.quota, permissions.status, close_session | calls counted; grants listed; audit total |
| 2026-07-28 | server/discover, open_session, list/open, export.musicxml, close | supported versions; score-partwise |
| - | close stdin | exit 0 <= 10 s; stdout pure; workspace digest unchanged |

## Transcript (automated evidence)

`{kind, server_args, steps: [{era, method, tool, ms, ok}], tool_calls, server_exit_code, workspace_unchanged}`
