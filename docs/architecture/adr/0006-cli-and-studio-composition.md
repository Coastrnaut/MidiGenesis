# ADR 0006: The CLI depends on the core only; the studio composes all layers

Note (2026-12-04): the studio (`mg_gui`) now links `mg_qtsupport`, `mg_mcp` and `mg_workspace_qt`; the Qt-free studio command family (`mg_studio_cli`, host `midigenesis_studio_core`, MG-662) links only `mg_core` and `mg_mcp`.

## Status
Accepted (2026-11-30, MG-143)

## Context
The CLI must work in headless and Qt-free builds; the studio integrates every capability.

## Decision
The `midigenesis` CLI links and includes only the core. The studio (`mg_gui`, `midigenesis_studio`) may depend on the core, the service layer and Qt Widgets.

## Consequences
Every CLI feature is available in the Qt-free core build; provider features in the CLI, if ever added, require a new ADR.

## Rules
- cli-core-only
- cli-links-core-only
- studio-cli-links-core-mcp-only
