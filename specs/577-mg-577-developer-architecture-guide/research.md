# Research: MG-577 Developer architecture guide

Read-only inspection of main (2026-12-01); no external sources (S960..S969 unused).

| Topic | Where |
|---|---|
| Layers and rules | `docs/architecture/boundaries.md`, `docs/architecture/dependency-rules.json` (9 include, 6 link, 5 construct rules), `scripts/arch_check.py` |
| ADRs | `docs/architecture/adr/0001..0008`, `docs/round3/adr/0001-workspace.md` |
| Single authority | `include/midigenesis/workspace/service.h`, `store.h`, `writer_queue.h`, `read_model.h`, `docs/round3/architecture/edit-paths.md`, `scripts/edit_paths_check.py` |
| Command bus | `include/midigenesis/workspace/commands.h`, `include/midigenesis/shell/commands.h` |
| State graphs | `workspace/revision_graph.h`, `orchestration/task_dag.h`, `session_service.h`, `orchestration/state.h` |
| Rendering | `pianoroll/drawlist.h`, `backend_select.h`, `render_cache.h`, `src/gui/pianoroll_raster.h`, `pianoroll_accel.h`, `core/jobs.h` |
| Extensions | `mcp/tool_registry.h`, `mcp/role_tools.h`, `mcp/song_workspace.h`, `qt/provider_factory.h`, `qt/extensions.h`, `qt/sandbox.h` |

## Decisions

1. **One guide in docs/guides.** Rationale: docs_check covers links there. Alternative: docs/architecture (kept for
   ADRs and the rule file; boundaries.md links the guide).
2. **Dependency table equals the rule file.** The checker compares sets and ADR numbers, so the guide cannot drift
   from `arch_check.py`'s input. Alternative: prose only (rejected: not checkable).
3. **ADR index completeness** by globbing both ADR folders.
4. **Legacy paths named as legacy**: CLI `.mgproj`, in-memory MCP sessions, the in-memory composer panel; they do not
   write workspace songs.
5. **Enforcement names required**: `workspace-writes-service-only`, `workspace-open-hosts-only`, `core-no-qt`,
   `core-links-no-qt`, `governance.architecture`, `governance.edit_paths`.
