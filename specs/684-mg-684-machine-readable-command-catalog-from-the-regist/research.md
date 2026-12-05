# Research: Machine-readable command catalog (MG-684, R6-062)

## R1 Source of truth for the catalog
- Decision: a trailing `CatalogInfo` member on the existing `mg::studio::CommandRow`; the catalog iterates `Registry::rows()`.
- Rationale: the registration table is the one command table of Round 6 (R6-061); a trailing member keeps every existing
  positional `r.add({...})` row compiling, so concurrent features do not conflict with this change.
- Alternatives: a separate metadata table keyed by command name (rejected: it would be edited per group, contradicting
  Clarification Q3); deriving schemas from handler code (impossible in C++ without reflection).

## R2 Schema dialect
- Decision: the draft 2020-12 subset of `mg::mcp::checkSchema` / `mg::mcp::validate` (Clarification Q1).
- Rationale: already linked by mg_studio_cli; refuses unsupported keywords, so schemas are never silently permissive.
- Alternatives: full JSON Schema library (new dependency, rejected).

## R3 Where the checks live
- Decision: one Qt-free C++ check program with five modes in the `mg_core_tests` runner.
- Rationale: owner rule 2026-12-04 (C++ first, no new Python tooling); the docs and coverage checks need the in-process
  registry, which mg_repo_check (mg_core only, no process start) cannot reach.
- Alternatives: `python -I` scripts (prompt text; superseded by the owner rule); mg_repo_check subcommands fed by a
  generated catalog file (extra fixture step, more moving parts).

## R4 Agent-interface basis
- Decision: concise commands, documented arguments with schemas, runnable examples and informative errors
  (`studio.usage.params` names the JSON pointer).
- Rationale: Yang et al. 2024, arXiv:2405.15793 (SWE-agent: the agent-computer interface design changes agent task
  success). Limitation: that study measures software-engineering agents, not this CLI; we claim nothing beyond the
  acceptance test.

## R5 Coverage extraction
- Decision: code spans only; entries from `## Enn` headers; feature instrument text = plan prompt block; owners from the
  entry's Features line or the section id; pending status from the ledger through the id map.
- Rationale: prose mentions ("studio host executable") are not commands; code spans are how the frozen texts name
  commands (measured: 13 of 42 entries carry studio references, all in code spans).
- Alternatives: whole-text scan (false positives), fixed entry range (forbidden by the prompt).

## R6 Versioning
- Decision: `mg.studio.catalog/1`, minor = entry count; removals keep a deprecation entry; docs regeneration refuses a
  lower minor (Clarification Q2).
