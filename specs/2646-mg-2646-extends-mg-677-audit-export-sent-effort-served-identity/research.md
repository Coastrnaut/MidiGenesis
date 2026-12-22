# Research: MG-2646

## R1 Requested id
- Decision: `requested_model` = `requestedModel` when set, else `model`; `served_matches_requested` = (requested == model).
- Rationale: the record writes `requestedModel` only when the served id differs (MG-657 fix 2026-12-03), so "empty"
  means "served what was asked".
- Alternatives: export only when different (rejected: AC-3 asks for a per-call check; an absent key is ambiguous).

## R2 Effort none vs unknown
- Decision: null per call when no effort was sent (MG-2620 does not tell "none sent" from "audit older than MG-2620");
  summary bucket `none`.
- Alternatives: a separate "unknown" bucket (rejected: the record cannot tell them apart; noted for the split).

## R3 Grouping
- Decision: configuration key unchanged; counts inside. `model_names_check` expects two summaries for two pins.

## R4 Golden
- Decision: one regeneration with `--write-golden` after MG-2647 part 1's fields are in; old sha256
  41bd9e1a6d70ed2616e990629b0481a2f0531b91485675d28c062fc4cb51d9ed.
