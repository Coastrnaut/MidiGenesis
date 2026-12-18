# Research: MG-3689

## R1 Where the served model comes from
- Decision: from the runner's attempt record field `model_served` (the provider response's model as the route reported
  it) and `route_actual`; the requested model stays in the header's arm.
- Rationale: the runner already records them before display (MG-3656); importing avoids a second source of truth.
- Alternatives: change the runner to write song records (larger, changes MG-3656 contracts); trust a driver-typed value
  (no link to the route).

## R2 One schema switch, not a new module
- Decision: validateHeader, appendEvent and checkRecord branch on the header schema; version 1 code paths are left as
  they are.
- Rationale: /1 records must read unchanged (SC-002).

## R3 Trace digest
- Decision: the post-step takes an optional trace file (`mg.edit.trace/1` JSON, MG-3649) and records the sha256 of its
  bytes; without one, kind first is `none` and other kinds are `pending`. A later step event named trace resolves it.
- Rationale: the existing step name `trace` (MG-3659 data rules) already exists; no new event kind is needed.
- Alternatives: compute the trace in the post-step (needs the before chart and directives the post-step does not have).

## R4 Hand edits and overrides
- Decision: refused at append in version 2 study records, flagged elsewhere; check reports any that slipped in.
- Rationale: matches the lead's "refused or flagged" and keeps non-study records usable for owner-directed edits.

## R5 Gated flag
- Decision: `build.gated` true requires `build.gate_ref` text; nothing is verified.
- Rationale: an honest claim with a reference a reviewer can follow, no network or gate lookup in core.
