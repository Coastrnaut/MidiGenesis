# Research: MG-683 Round 6 scripted journeys

## R1 Deterministic summaries

- Decision: compare exit codes, ok flags, error codes, outcomes, content/music/score/plan/MIDI hashes and counts; never revision, branch or workspace ids, and never createdAt.
- Rationale: `create` takes no clock, so ids carry wall-clock time; content hashes are seed- and plan-determined (verified: two runs of the same plan apply give the same content_hash fe2afe2a...).
- Alternatives: fixing every id through a clock (rejected: `create` and `compose` take none).

## R2 One clock per writing step

- Decision: each studio step gets `--clock 2026-01-01T00:00:SSZ` with SS rising.
- Rationale: two writing steps with the same clock and seed produced `ws.store.constraint: UNIQUE constraint failed: events.id` (observed in the design probe).

## R3 Promotion on a second fresh workspace

- Decision: workspace B holds only the offline compose and the promotion.
- Rationale: promotion requires a candidate proposed by an assistant (`ws.promote.candidate` for a person's plan apply), and after plan apply main holds a plan, which the merge reports as conflict `plan_not_merged`.

## R4 MCP over stdio from CMake

- Decision: fixed JSON-lines request files, one server run per phase (4 runs); later phases are written after reading earlier answers.
- Rationale: the promote apply names the target token (`w1-<sequence>-<hash>`) that only the preview reports, and the candidate revision comes from song.info after the compose. `execute_process` cannot hold an interactive pipe; the server answers all requests on stdin and exits at end of input. `song.compose_draft` with `critique_rounds` 0 stays inside the tool time budget (1 critique round exceeded it in the probe).

## R5 Zero outbound connections

- Decision: shown by the product's own reports on fresh workspaces: no step selects a provider; `provider_calls` 0 in compose (CLI and MCP); the MCP server is started without any provider option. The machine-level socket canary stays the E15 egress test (MG-779).
- Rationale: the executables link the provider and Qt network code (import tables list winhttp/ws2_32), so a static import check cannot show absence; a socket poll per child from a CMake script is not reliable for short-lived children.
- Alternatives: proxy env to a dead port (proves nothing when no request is attempted).

## R6 Export report

- Decision: the legacy `midigenesis export SONG.mgproj --dir OUT --name song --no-audio` (MG-648 export_report.json) on the song written by `studio snapshot --out song.mgproj`.
- Rationale: the export report is produced by the legacy export path only.
