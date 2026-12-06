# Implementation Plan: Role task and proposal commands

**Branch**: `feat/mg-688-872-keys-roles-probes` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/688-mg-688-role-task-and-proposal-commands/spec.md`

## Summary

Seven studio commands. `role list|show` read the existing 20 role profiles and their curated tool sets. `role run`
binds the role's existing in-app tool set (MG-361 `buildRoleClientTools`: read, analyze and the propose tool
`song.propose`, which stores a candidate on a new draft branch and never touches main) to the opened song and runs one
MG-174 tool loop on the in-process mock or replay provider selected with `--provider` (MG-685 `resolveProvider`). Every
staged candidate becomes a proposal record (workspace event `studio.proposal.staged`). `proposals accept <id> --base
<rev>` is the only commit path: it checks `--base` against the main head (stale: `ws.service.stale`, 7) and promotes the
candidate through the MG-654 merge action (`runMergeAction`, promote): the three-way promotion with lock checks
(`ws.merge.locked`, 7, the lock named) and conflict refusal (`ws.merge.conflicts`, 7). `proposals reject` records
`studio.proposal.rejected`. `--events` writes each tool-loop event as one JSON line on standard error.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_studio_cli (studio core, MG-685 provider selection), mg_mcp (MG-361 role client tools; the
tool-service layer), mg_core (`ai` tool loop, `orch` role profiles and tool sets, `workspace` service, events, merge action)
**Storage**: the song workspace: draft-branch candidates (existing), proposal records as workspace events
`studio.proposal.staged|accepted|rejected` (payload: proposal JSON); no new tables
**Testing**: Qt-free `r6_studio_roles_check` (core.r6_studio_role_run, core.r6_studio_proposal_accept, MemoryWorkspaceStore,
in-process `run()`); `cli.r6_studio_roles` drives midigenesis_ws on a temporary project directory
**Target Platform**: Windows x64
**Project Type**: CLI library + hosts
**Performance Goals**: a mock role run finishes in seconds
**Constraints**: offline (mock and replay only), no new role, unchanged tool subsets, R6-061 exit table, no commit outside accept
**Scale/Scope**: 7 commands, 2 handler files, 1 test program, 1 cmake file

## Constitution Check

- Qt-free core / no network: handlers are Qt-free; providers are the in-process mock and replay only. PASS.
- Offline default, no silent fallback, no resend: `role run` without `--provider` exits 7; a provider failure exits 10;
  one tool loop per call, never re-run. PASS.
- Transactional changes and approvals, locks: role output is staged only; accept goes through the workspace service's
  promotion with stale and lock checks. PASS.
- Musical tool registry, 20 role profiles: reused unchanged. PASS.

## Project Structure

```text
src/mcp/studio/studio_roles.cpp     role list|show|run (includes midigenesis/mcp headers: tool-service layer folder)
src/cli/studio_proposals.cpp        proposals list|show|accept|reject (Qt-free, no mcp headers)
src/cli/studio_core.h/.cpp          addRoleCommands/addProposalCommands declarations; options --task, --events, --base
src/cli/studio_commands.cpp         registration
tests/cli/studio/roles/roles.cmake, roles_check.cpp
tests/cli/studio/audit/coverage-map.json, docs/lab/reference/cli/* regenerated
```

## Design

1. **role list** → `orch::builtinRoleProfiles()`: `{roles: [{id, name, tools}]}`, `count` 20. **role show <role>** →
   profile plus `orch::roleToolEntries(role, Workspace)` names and classes; unknown → `studio.usage.role` (2).
2. **role run <role> --task TEXT --provider mock:<file>|replay:<file> [--events] [--max-turns N]**: resolve the provider
   (MG-685); `offline` or absent → `studio.role.provider_required` (7). Build tools with `mcp::buildRoleClientTools(
   mcp::inAppRegistry(), role, service, run)`; request = role system text + task (user turn), tool loop with
   `maxIterations` = 4 (2..8, the MG-611 default). Loop failure → its provider code mapped to `studio.provider.<kind>`
   (10); nothing resent. Each `run.proposals` entry → event `studio.proposal.staged` (`--project` songs; in `--input`
   mode the result only). Result: `{role, task, provider_class, is_mock, provider_calls, tool_calls, proposals[], main_head}`
   with `outcome` `staged` or `no_proposal`.
3. **proposals list|show** read the events (latest state per proposal id = candidate revision id). Unknown id →
   `studio.usage.proposal` (2).
4. **proposals accept <id> --base <rev>**: missing `--base` → `studio.usage.base` (2); state not staged →
   `studio.proposals.not_staged` (7); `--base` not the main head → `ws.service.stale` (7); then `runMergeAction{promote,
   into main, candidate, candidateHash, baseToken}`; refusals keep their codes (locked, conflicts: 7). On success event
   `studio.proposal.accepted` with the new revision. `--dry-run` stages only (`apply` false), writes nothing.
5. **proposals reject <id> [--reason TEXT]** → event `studio.proposal.rejected`; main unchanged.
6. **Exit map additions**: `studio.role.provider_required`, `studio.proposals.not_staged` → 7 (exact rows); the rest uses
   existing families.

## Assumptions

- Bulk accept: no; one proposal per accept call (each acceptance an explicit, recorded person action).
- Role runs use the MG-174 tool loop in memory; the durable composer-session loop records (MG-494/611) need a composer
  session task and stay with the studio; the CLI's durable trace is the proposal events plus the `--events` lines
  (reversible lead decision 2026-12-06).
- Files: role commands live in src/mcp/studio/studio_roles.cpp because they include tool-service headers (MG-692 rule);
  the prompt named src/cli/studio_roles.cpp (deviation recorded).

## Implementation decisions (2026-12-06, reversible lead decisions)
- A model call the tool loop refuses (a tool outside the role's subset, an invalid input, the turn limit: `tool.*`)
  exits 7 with the exact row `studio.role.tool_refused`; the result printed beside the error lists what ran (0 handlers
  for an unknown tool) and nothing is resent. Provider failures keep the MG-685 mapping `studio.provider.<kind>` (10).
- `role run` does not pass the MG-685 consent gate or budget ledger: it runs only the in-process mock and replay
  providers (0 USD, no outbound connection), and the contract's exit list has no 8 or 9. A real provider stays refused
  (`studio.provider.unavailable_in_cli`, 7). Conservative: nothing is sent anywhere.
- The studio mock (`mock:<script>`) now declares tool use, so authored replies may call tools; a plain `provider send`
  offers no tools, so its behaviour is unchanged.
- `role run --dry-run` resolves the provider and builds the tools but sends nothing (outcome `would_run`, 0 calls).
- The studio action audit maps the R6-065 studio items: candidate decisions to `proposals accept`, make variations and
  regenerate to `role run`, remove candidates to `proposals reject`, take review to `proposals show`, the MCP
  `candidate.*` tools to `proposals list`, and the "Reset choices" confirmation to `none:confirm`.

## Evidence

`.autonomy/evidence/MG-688/`: named-tests.log and the `cli.r6_studio_roles` transcript.

## Complexity Tracking

None.
- The `proposals accept` output schema leaves `revision` and `content_hash` undeclared (they are null on a dry run,
  and the catalog schema subset has no nullable types); the envelope carries both.
