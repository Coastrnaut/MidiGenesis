# ADR 0004: Provider transport lives in the Qt service layer

## Status
Accepted (2026-11-30, MG-143)

## Context
Claude Messages API, local OpenAI-compatible endpoints, credentials and the networking policy need Qt Network, TLS and settings storage.

## Decision
`mg_qtsupport` owns provider transport, credentials, network policy, workers, playback and the library. It may depend on the core, never on the studio (no widgets) or the tool service.

## Consequences
The same transport serves the studio and the tool service; GUI concerns stay in the studio.

## Rules
- service-no-studio
- service-links-no-studio
