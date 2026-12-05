# ADR 0003: Orchestration state and role contracts live in the core

## Status
Accepted (2026-11-30, MG-143)

## Context
Composer orchestration (MG-202..221) holds composition state, role contracts, proposals and revision logic, and needs a language model for some roles.

## Decision
State, role contracts, typed proposals and conflict resolution are Qt-free core code. Model calls happen only through an abstract provider interface declared in the core and implemented in the service layer (MG-167); core code must not include transport headers.

## Consequences
Orchestration is testable with deterministic mock providers in the core preset; real providers are injected by the studio, CLI or tool service.

## Rules
- orchestration-no-transport
