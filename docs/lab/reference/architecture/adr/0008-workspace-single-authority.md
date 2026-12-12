# ADR 0008: One authority for song versions and checked workspace boundaries

## Status
Accepted (2026-11-30, MG-336)

## Context
Studio 2.0 moved the song into one workspace database owned by the workspace service (ADR R3-0001,
docs/lab/engineering/rounds/round3/adr/0001-workspace.md). The studio document, MGL editor, workbench, composer session, workspace command line,
legacy import and the assistant host (MCP) all change music, and each must do so through the service's single
compare-and-commit path; a second code path that writes versions would bring back the stale-overwrite class the
workspace removes. The new modules (workspace contracts, piano-roll and timeline models, the Qt Sql storage adapter
and the workspace command-line programs) were not yet covered by the MG-143 dependency rules. Architecture checks that
run in every gate are a form of fitness function: an automated, objective test of an architectural property (S596).

## Decision
- The Qt-free core layer also covers src/workspace, src/pianoroll and src/timeline (and their headers), so the core
  rules of ADR 0001 and 0002 apply to them.
- Layer `storage` (src/workspace_qt, target mg_workspace_qt) may use Qt Core and Qt Sql only: no Widgets, Gui or
  Network includes or links, no studio, service or tool-server headers.
- Layer `wscli` (src/cli_ws; mg_ws_cli, midigenesis_ws, midigenesis_ws_mcp) may use the core, the storage adapter
  and the tool-server library only: no Widgets, Gui or Network, no studio or provider service. Amended 2026-12-12, see below.
- Only the workspace service and the storage implementations call the store's write operations (workspace, branch,
  head, revision and checkpoint records). Every other component submits changes through the service.
- Only the storage adapter, the studio document and the workspace command-line programs open workspace databases or
  project locks.
- Every edit path is listed in docs/lab/engineering/rounds/round3/architecture/edit-paths.md and checked against the tree by
  `mg_repo_check edit-paths` (tools/repo_check/checks/edit_paths.cpp, CTest governance.edit_paths; ported from
  scripts/edit_paths_check.py by MG-836).

### Amendment 2026-12-12 (MG-1196 T011, owner decision option A)
Owner, PM session 2026-12-12 10:16 EST, on the MG-1196 question (A: link the studio command line to the network, B: a
separate local host, C: a narrower scope): "Link studio to network".

`mg_ws_cli` and `midigenesis_ws` may link the service layer (`mg_qtsupport`), and one file, `src/cli_ws/studio_host.cpp`,
may include its provider factory and provider settings headers (rule `wscli-no-gui-network`, `allow_includes`), for one call: `studio critique s5a` to `local:qwen`. Consent is checked first, the network
mode is local-only (loopback), redirects are refused, and there is one request with no retry and no other provider.
Every other service header, and network, Widgets and Gui headers, stay forbidden in the whole layer, and `midigenesis_ws_mcp` still links no
network or service code.

## Consequences
A new front end must call the service (directly or through the shared command contract) and is caught by the checks
otherwise; a new kind of change needs an inventory row. Tests and test tools may still construct stores directly to
exercise them. The rules cover production sources under src/ and include/.

## Rules
- storage-no-gui-network
- wscli-no-gui-network
- storage-links-core-sql-only
- wscli-links-no-gui-network
- wscli-links-no-gui
- workspace-writes-service-only
- workspace-open-hosts-only
