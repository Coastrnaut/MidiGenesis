# ADR 0001: The composition core is Qt-free and network-free

Note (2026-12-04): since Studio 2.0 `mg_core` also builds workspace, pianoroll, timeline, arrange, shell and composer (`MG_CORE_MODULES` in src/CMakeLists.txt); ADR 0008 extends the core layer to them.

## Status
Accepted (2026-11-30, MG-143)

## Context
The constitution requires an offline, deterministic core that builds without Qt, GPUs, models or a network. Later work adds language-model providers, which tempts direct network code in composition logic.

## Decision
`mg_core` (core, midi, theory, generators, ai, analysis, evolution, export, mgl, orchestration) includes no Qt headers, no operating-system network headers and links no Qt library, directly or transitively. Network access exists only in the Qt service layer behind the MG-139 policy.

## Consequences
The core builds in the `windows-msvc-core` preset and can be reused headless (CLI, tool service). Provider calls from core logic go through an interface implemented outside the core (ADR 0003).

## Rules
- core-no-qt
- core-no-network
- core-links-no-qt
