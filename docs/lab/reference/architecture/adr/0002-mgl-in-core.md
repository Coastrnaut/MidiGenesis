# ADR 0002: MGL lives in the core

## Status
Accepted (2026-11-30, MG-143)

## Context
The Music Genesis Language (MG-147..166) parses, validates and compiles to the canonical Composition. It must run in the CLI, the tool service and the studio, and in tests without Qt.

## Decision
MGL is part of `mg_core` (`src/mgl`, `include/midigenesis/mgl`). It may use core modules (score, time, theory, generators registry) and must not include service, studio or tool-service headers.

## Consequences
One deterministic compiler for every front end; MGL never performs I/O beyond what callers pass in.

## Rules
- core-no-outer-layers
