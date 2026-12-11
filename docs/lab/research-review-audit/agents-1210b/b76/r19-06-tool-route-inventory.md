# R19-06: tool and route fidelity inventory (b76)

Date: 2026-12-10 (EST). Doc-only research agent. Nothing was built, run, sent or spent. No RC1 outcome was read. No
existing file was edited. Code is read with `git show 3190b5597:<path>` (the 2026-12-09 freeze-candidate merge, the
commit b70 part 4 cites). Short forms as in part 4: `rv:` = `tests/tools/real_validation.cpp`, `fsw:` =
`src/orchestration/full_song_workflow.cpp`.

## Item text

Steer §13.R3 §5 (steer.md at `origin/round8/integ` 6fad041ef, line 808): "R19-06 / A / M. Tool and route fidelity
inventory: map access policy and transport." Acceptance: "23 proposed names mapped to stage/schema/side effect/
availability, actual MCP vs adapter vs mock labelled; unknown explicit." Dependencies: H1, H2; 0 USD.

Disposition: extend RP, reopened 12-10 (b70 `part-5-7-8-9-11.md` §5.2 row 06, commit 631eb6157). 13.R5 §5 (steer.md
lines 2013-2019) has since withdrawn the 23-name proposal and prefers the curated per-role generation-assistance sets,
with the six read-and-check tools as the narrower fallback. The inventory below therefore covers the 23 names (the
acceptance text) and adds the facts the 13.R5 choice needs.

## What was done

1. Read each of the 23 registrations at 3190b5597 and recorded its side-effect class and capability.
2. Read the role sets (`src/orchestration/role_tools.cpp:31-94`) and role kinds (`role_tools.cpp:102-110`) to map each
   name to the roles and stages (planning, generation, analysis) that offer it.
3. Read how each route reaches a tool: role sessions (`src/orchestration/role_tool_session.cpp:20-37`), the fullsong
   window route (fsw:390-401, rv:1663-1850, rv:2029-2044), and the stdio server catalogue
   (`tests/fixtures/mcp/interop/tools.catalog.txt`, 80 lines).
4. Labelled each route MCP, adapter, harness or mock, and wrote "unknown" where the code read does not settle it.

## Labels used

| Label | Meaning | Evidence |
|---|---|---|
| MCP (stdio) | Exposed by the `midigenesis` stdio MCP server in `tools/list`. | The interop catalogue lists `<name> <digest>`; digest = SHA-256 of the tool entry as `tools/list` returns it, whitespace removed (`tests/cmake/mcp_stdio_test.cmake:140-143`). |
| adapter | The same registry handler called in process through the provider tool loop; no MCP transport. | Role sessions: registry entries go through `policy_->registryTool(e)` (`role_tool_session.cpp:33-34`); loop is `ai::runToolLoop` (`role_tool_session.cpp:42`). |
| harness | A different implementation with a similar meaning, written in the test harness; not the registry handler. | rv:1663-1668 says the registry `score.*`/`evaluate.*` tools "cannot read a workflow draft branch", so the harness has its own `score_*` readers (rv:1697-1815) and `window_check_draft` (rv:1844). |
| mock | A stand-in tool implementation. | None of the 23 names has a mock tool implementation in the files read. A mock **provider** can drive the loop; that is a provider mock, not a tool mock. Whether any test replaces a registry handler: unknown. |

## Inventory of the 23 names

Side effect and capability are from the registration line. Stage = the role kind of each role that offers the tool
(P planning, G generation, A analysis; `role_tools.cpp:102-110`). "Reads" says whether the tool needs an opened score
(`score.read`, which needs a workspace or project target) or reads only the catalogue or its own input. The stdio
column gives the catalogue line and the first 12 hex digits of its digest. The fullsong column is the window route as
shipped at 3190b5597.

| # | Name | Registration | Side effect | Capability / reads | Role sets (stage) | stdio MCP (line, digest) | Fullsong window route |
|---:|---|---|---|---|---|---|---|
| 1 | mgl.validate | `src/mcp/mgl_tools.cpp:320` (sideEffect :329) | ReadOnly | `mgl.read`; MGL text in the input, no workspace | lead_composer (P), form_specialist (P) | 61, ec984d35a537 | not offered |
| 2 | score.summary | `src/mcp/inspection_tools.cpp:475` | ReadOnly | score target (opened project or candidate) | none | 75, 452bf58d787f | not offered; harness `score_summary` with `--rich-tools yes` (rv:1697) |
| 3 | score.sections | `inspection_tools.cpp:492` | ReadOnly | score target | none | 74, 3ea9563cbbb6 | harness `score_sections` with `--rich-tools yes` (rv:1730) |
| 4 | score.notes | `inspection_tools.cpp:501` | ReadOnly | score target | none | 72, b8e389397306 | harness `score_notes` with `--rich-tools yes` (rv:1748) |
| 5 | score.harmony | `inspection_tools.cpp:514` | ReadOnly | score target | none | 70, 00f17cb589b4 | harness `score_harmony` with `--rich-tools yes` (rv:1787) |
| 6 | score.motifs | `inspection_tools.cpp:527` | ReadOnly | score target | none | 71, 7cb27164da99 | harness `score_motifs` with `--rich-tools yes` (rv:1815) |
| 7 | engines.search | `inspection_tools.cpp:539` | ReadOnly | `catalog.read` (:549) | genre_specialist (P) | 15, d10d96bcb8a6 | not offered |
| 8 | generator.describe | `src/mcp/generator_tools.cpp:278` | ReadOnly | `catalog.read` (:287) | genre_specialist (P) | 37, 521186905167 | not offered |
| 9 | generator.run | `generator_tools.cpp:288` | ReadOnly | `catalog.read` (:292) | none | 40, ab5578cf5358 | not offered |
| 10 | harmony.progression | `src/mcp/harmony_tools.cpp:360` | ReadOnly | `catalog.read` (:364) | lead_composer (P), harmony_specialist (G) | 45, dd7148ad75d2 | not offered |
| 11 | harmony.cadence | `harmony_tools.cpp:372` | ReadOnly | `catalog.read` (:375) | music_theorist (G), harmony_specialist (G) | 43, b5f9316390eb | not offered |
| 12 | harmony.voicing | `harmony_tools.cpp:428` | ReadOnly | `catalog.read` (:436) | music_theorist, harmony_specialist, bass_specialist, counterpoint_specialist, orchestrator (all G) | 47, c288339d3338 | not offered |
| 13 | melody.motif | `src/mcp/melody_tools.cpp:361` | ReadOnly | `catalog.read` (:369) | melody_specialist (G) | 51, aa8883ca49bf | not offered |
| 14 | melody.phrase | `melody_tools.cpp:370` | ReadOnly | `catalog.read` (:378) | melody_specialist (G) | 52, 7ac009c5583f | not offered |
| 15 | melody.constrained | `melody_tools.cpp:379` | ReadOnly | `catalog.read` (:386) | melody_specialist (G) | 49, 7547bcc8d414 | not offered |
| 16 | rhythm.drums | `src/mcp/rhythm_tools.cpp:511` | ReadOnly | `catalog.read` (:518) | rhythm_specialist, percussion_specialist (G) | 66, 4a29dec379d5 | not offered |
| 17 | rhythm.groove | `rhythm_tools.cpp:519` | ReadOnly | `catalog.read` (:527) | rhythm_specialist, bass_specialist, expression_specialist (G) | 68, fc961dacefee | not offered |
| 18 | rhythm.accent | `rhythm_tools.cpp:528` | ReadOnly | `catalog.read` (:538) | rhythm_specialist, expression_specialist (G); rhythmic_analyst (A) | 64, c51daa7ddf94 | not offered |
| 19 | arrangement.templates | `src/mcp/arrangement_tools.cpp:445` | ReadOnly | `catalog.read` (:452) | lead_composer, form_specialist, genre_specialist (P); orchestrator (G); mix_texture_reviewer (A) | 6, ead44620c86f | not offered |
| 20 | arrangement.sections | `arrangement_tools.cpp:453` | ReadOnly | `catalog.read` (:466) | lead_composer, form_specialist (P); orchestrator (G) | 5, a2e57cfec02c | not offered |
| 21 | arrangement.density | `arrangement_tools.cpp:423` | ReadOnly | `score.read` (:433) | none | 2, e0fb6e4b758a | not offered |
| 22 | evaluate.gate | `src/mcp/evaluation_tools.cpp:634` | ReadOnly | `score.read` (:647) | none | 20, 98250a7c6978 | not offered (route has client tools `evaluate_metrics/diagnose/compare`, `durable_critique.cpp:429, 451, 485`, offered at fsw:396) |
| 23 | evaluate.diagnose | `evaluation_tools.cpp:707` | ReadOnly | `score.read` (:720) | none | 19, 951b612c583c | as row 22 |

Counts: 23 of 23 are `ReadOnly` and 23 of 23 are in the stdio catalogue. 14 are in at least one role set, 9 in none
(rows 2-6, 9, 21-23), matching b70 part 4 §6.1 (lines 157-173). 16 read only the catalogue or their own input; 7 need
an opened score (rows 2-6, 21-23). None of the 23 is offered by the fullsong window route under its own name.

## Route summary: access policy and transport

| Route | How tools reach the model | Transport label | Caps and loop settings | Source |
|---|---|---|---|---|
| In-app role session (composer roles) | Role set entries; core `song.*` tools via `songClientTool`, registry entries via `policy_->registryTool` | adapter (registry) plus core song tools; no MCP transport | at most 16 per role (`include/midigenesis/orchestration/role_tools.h:26`, checked at `role_tools.cpp:199`); at most 20 strict tools per request (`include/midigenesis/ai/toolloop.h:20`); default loop 8 provider calls, 8 tool calls per turn, 16000-character results (`toolloop.h:51-55`) | `role_tool_session.cpp:20-43` |
| Workspace binding | Adds `song.read`, `song.history`, `song.propose` (registry, workspace only) | adapter | as above | `role_tools.cpp:18-21` |
| Fullsong window route, arm T, `--rich-tools no` | Three `evaluate_*` client tools only | harness client tools (not registry) | `ai::runToolLoop(guarded, req, tools)` with default options (fsw:401) | fsw:396-401; `durable_critique.cpp:428-485` |
| Fullsong window route, arm T, `--rich-tools yes` | Adds harness `score_*`, `window_check_draft`, and `metrics_catalog` | harness; `metrics_catalog` calls `mcp::ToolRegistry` in process (adapter) | as above | rv:1694-1850, rv:2029, rv:2041-2044 |
| Fullsong window route, arm P (plan-only) | No tools | none | single send | fsw:391-394 |
| stdio MCP server | `tools/list` over JSON-RPC stdio, workspace sessions by opaque ids | MCP | server limits differ from the in-app loop; exact limits not read here (unknown) | catalogue fixture; `tests/cmake/mcp_stdio_test.cmake:140-143` |
| Claude Code over MCP | External client calling the stdio server | MCP, different system under test | the client's own loop and budget | b70 part 4 §4 (lines 99-126) |

## Facts that bear on the 13.R5 choice (curated generation-assistance sets)

1. **No registry tool reaches the fullsong route today.** The curated per-role sets exist only in role sessions. Using
   them in fullsong windows needs a new binding (role per window and stage). This is b70 part 4 §6.4 item 1 and v4
   [engineering confirms E2, E3] (`b87-study400-design-v4.md:263-271`).
2. **Generation helpers read no score.** Rows 7-20 are `catalog.read` and take their musical context from their
   arguments, so they are draft-safe by construction (they cannot read the wrong snapshot). Whether their arguments
   should carry the current draft is a design decision, not a code fact.
3. **Readers and checks are not draft-safe.** Rows 2-6 and 21-23 need an opened score target and cannot read a
   workflow draft branch (rv:1663-1668). The harness readers are the only draft readers.
4. **Metric leakage candidates.** 13.R5 asks for no metric catalogues or evaluate metrics and no indirect metric
   leakage (steer.md line 2017). Rows 21 (`arrangement.density`, "Measure density per section"), 22 and 23 return
   measurements. In role sets, `song.metrics` and `metrics.catalog` are present in many roles (`role_tools.cpp:33-90`)
   and would also need removal or a flag. Whether a generation helper's output carries a metric value: unknown until
   each output schema is checked (part 4 §6.4 item 3).
5. **Role-specific parameter narrowing.** Role sets pass a list of optional parameters per tool, for example
   `melody.motif {bars, length}` and `rhythm.groove {template, amount}` (`role_tools.cpp:43-75`). So the same tool can
   expose different schemas in different roles. Any census must hash the schema as offered per role, not the
   catalogue entry.
6. **Digests available today.** The catalogue digest is a stdio `tools/list` entry digest, not the in-app strict schema
   digest and not a handler digest. Neither of the latter is published (unknown).

## Unknowns, stated

| Unknown | Why it matters | Who closes it |
|---|---|---|
| Per-role, per-stage list actually offered in a fullsong window | The treatment definition | engineering, part 4 §6.4 item 2; v4 E3 |
| In-app strict schema sha256 per tool as offered, and handler digest | Pinning and MG-1135 parity | engineering, part 4 §6.4 item 3 |
| Optional and union-typed parameter counts per request for a chosen set (caps 24 and 16, `structured.h:42-43`) | Whether a set fits one request | engineering census |
| stdio server limits (calls, result size) | Parity wording | engineering, MG-1135 (proposed) |
| Tool-definition token cost per request | Matched resources and cost ceiling | engineering 0 USD mock census, part 4 §6.4 item 6 |
| Whether any test substitutes a mock tool handler | "mock" label | engineering |
| Whether the inventory still holds on the study build | Code moves after 3190b5597 | re-run this table on the pinned study commit |

## Sources

- steer.md at `origin/round8/integ` 6fad041ef: line 808 (R19-06 row), lines 2013-2019 (13.R5 §5).
- `docs/lab/research-review-audit/agents-1210b/b70/part-4-study400-verdict.md` at 631eb6157: §4 lines 99-126, §6
  lines 155-213.
- `docs/lab/research-review-audit/agents-1210b/b70/part-5-7-8-9-11.md` at 631eb6157: §5.2 row 06.
- `docs/lab/research-review-audit/agents-1210b/b87-study400-design-v4.md` at 96bdb808e: §2.5 lines 245-271.
- Code at 3190b5597: `src/mcp/{mgl,inspection,generator,harmony,melody,rhythm,arrangement,evaluation}_tools.cpp`
  (lines in the table); `src/orchestration/role_tools.cpp:16-27, 31-94, 102-110, 190-205`;
  `src/orchestration/role_tool_session.cpp:20-43`; `include/midigenesis/orchestration/role_tools.h:26`;
  `include/midigenesis/ai/toolloop.h:20, 51-55`; fsw:390-401; rv:1663-1850, 2029-2044;
  `src/orchestration/durable_critique.cpp:428-485`; `tests/fixtures/mcp/interop/tools.catalog.txt`;
  `tests/cmake/mcp_stdio_test.cmake:140-143`.

## Acceptance check

| Acceptance words | Met? |
|---|---|
| 23 names mapped to stage | Yes, through role kinds; 9 names have no stage because no role offers them. |
| mapped to schema | Partly. Each name has its registration line and its stdio catalogue digest. In-app strict schema hashes per role are unknown (engineering). |
| mapped to side effect | Yes: all 23 `ReadOnly`, with capability. |
| mapped to availability | Yes, per route (role sessions, workspace, fullsong `--rich-tools no/yes`, stdio). |
| actual MCP vs adapter vs mock labelled | Yes, with "mock: none found; unknown whether any test substitutes one". |
| unknown explicit | Yes, table above. |

Result: **partial**. Everything readable from code at 3190b5597 is done. The route-native list for the chosen arm, the
schema and handler digests and the census are engineering items (part 4 §6.4).

## What remains after T6

- Re-run this inventory on the pinned study build once the lead supplies part 4 §6.4 items 1-6 (role binding,
  per-role per-stage list, digests, loop settings, MG-1135 status, 0 USD census).
- If the owner keeps 13.R5's curated sets, add one row per offered tool per role and stage with its schema hash and a
  metric-leak verdict, and check every set against 16 per role and 20 strict per request.
- Merge target: T9 (b70 part 5 §9.3).
