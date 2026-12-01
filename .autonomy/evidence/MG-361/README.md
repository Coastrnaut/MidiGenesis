# MG-361 Role context: evidence

This evidence comes from a worktree agent run on 2026-11-30, on top of MG-360 and main as of merge 064d2d4. The feature implements the owner amendment of 2026-12-01 (autocreator.md section 6).

## Logs

| File | What it shows |
|---|---|
| `red-phase-build.log` | Before the implementation existed, `test_role_context`, `test_mcp_role_tools` and `role_tools_check` failed to link with LNK2019 on `roleToolSets`, `buildTaskContext`, `recordTaskContext` and related functions. The headers and tests were already written. |
| `configure.log`, `build-release.log` | Full Release build with /W4 /WX. Debug was not built in the worktree, per the lead's rule. |
| `ctest-release-targeted.log` | 169/169 passed. This is the Release ctest over the role, session, workspace, provider, MCP, tool-loop and tool-use suites, plus `core.*`, `test_orch*`, `test_task*` and `governance.threat_model`. The run also includes the converge test T018. |
| `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log` | The Qt-free core preset: 70/70 `core.*` tests passed, including `core.role_tools`, which links only mg_mcp and mg_core. |
| `research-check.log`, `round3-research-check.log` | The source register is valid with S580..S586 added. The Round 3 research checks pass. |
| `arch-check.log`, `threat-check.log`, `workspace-access-check.log` | Architecture rules, threat-model surface (no shell, process or network calls), and workspace access. `threat-check.log` is the run after the rename fix described under "Threat-model finding". |

## What is tested

**Exact scope.** For a task scoped to bars 5..12 of the "Bass" track, the context's notes equal an independent filter: 16 notes, each with its id and lock flag.

**Locks and references.** A lock outside the scope still appears in the summary. The base revision id and token are present, and so are the task constraints, the score motifs, and the tool names from the per-role table.

**Minimized and bounded.**

- The song title, which is path-like, never reaches the context.
- A path-like track name in scope is refused with `orch.ctx.minimization`.
- A 1024-byte budget is refused with `orch.ctx.budget_too_small` rather than truncated.
- Bad options are refused.
- A snapshot that is not the task's base revision is refused with `orch.ctx.base`.
- An unknown scope track is refused with `orch.ctx.scope`.
- Two builds produce byte-identical text and the same hash.

**Recording.** The `task.context` event holds the hash, bytes, estimated tokens, base revision, tool-set version and tool names. It holds no note data or track text, and the session still loads with the event present.

**Tool-set table.**

- All 20 roles are covered, with at most 12 tools per role.
- The reviewer, the coordinator and the revision specialist have empty sets.
- Propose tools are given only to roles that propose changes.
- Injected violations are reported.
- The table exports to JSON.

**Validation against the in-app registry** (built-in tools plus song-workspace tools).

- Every set validates.
- Every projected schema passes `ai::checkProviderSchema` and offers no identity, path, session or project field.
- Each role fits within 20 strict tools, 24 optional parameters and 16 union-typed parameters.
- Injected `export.midi`, `workspace.open_session`, `score.notes` (a file-workspace tool) and an unknown `shell.run` are reported, along with a wrong declared class, an unknown optional parameter and an over-limit set.

During development, validation caught two real table errors before any test passed:

- `melody.phrase` takes `bars_each`, not `bars`.
- `role` is a musical-role filter, not an identity field.

**Staged proposals only.** A strict tool loop with a scripted mock provider (`ScriptedModelProvider`, local-compatible capabilities) reads the song (`song_read`, with the score included), then proposes a changed score (`song_propose`). After the run:

- The main token is unchanged.
- Exactly 1 staged proposal is recorded.
- The candidate is on a new draft branch and carries the change.
- `run.calls` lists both tools in order.

**Tools that are not offered never run.**

- A scripted `export_midi` call stops the loop with `tool.unknown`, and no handler runs.
- The independent critic is never offered `song_propose`.
- The reviewer gets no tools.
- An unknown role is refused.
- A stale propose token comes back as a tool error, and nothing is staged.

## Converge

Converge appended T018 (FR-008). The new test `mainChangedGuardStopsTheRun` edits main between two tool calls. It checks that the next call is refused with `mcp.roletools.main_changed`, that `run.mainChanged` is set, and that no further proposals are recorded.

## Threat-model finding

`scripts/threat_check.py` treats any `system(` token as a shell call. The MG-357 API `TaskActor::system()` matched it in four places, which would have failed `governance.threat_model` at the lead gate. A separate fix commit renamed it to `TaskActor::systemActor()`. The actor label is still "system".

## Limits

- Only mock providers were used. No real Claude or LM Studio call was made.
- No claim is made that tools improve results. MG-375 measures plan-only against tool-use runs.
- The tool sets are a documented starting point.
- Consent, budget, audit and response isolation come from the existing provider factory chain around the provider passed to the loop (MG-482..489). This feature does not construct providers.
- Attaching staged proposals to a task and showing them in the GUI belong to later features (MG-362 and after).
