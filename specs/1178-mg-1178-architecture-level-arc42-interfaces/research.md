# Research: Architecture level

## R1. arc42 skeleton, not template text
- Decision: use the eleven arc42 section names in order; write our own content.
- Rationale: arc42 gives a familiar map; its template licence differs from authored content (steer 11.8.3).

## R2. Interface list without building the product in docs CI
- Decision: a committed `interfaces.tsv` refreshed by hand from built tools' `--list-commands` (MG-1168) and the MCP
  tool list, with the build commit; staleness is a notice.
- Rationale: the docs job must never build or run the product (MG-1173); a reviewed table keeps the check offline.
- Alternatives: reading CI artifacts (adds a coupling to product CI artifacts; possible later via MG-1174's allowlist).

## R3. Risk-based depth
- Decision: detailed design required only for `high` components; `high` is mandatory for credential, consent, outbound,
  spend, outside-project writes and MIDI timing arithmetic.
- Rationale: DOC-V4 (avoid fake one-to-one detail); the listed areas carry CLAUDE.md safety rules or timing correctness.

## R4. Gaps as a field
- Decision: `component_gap` on `req`; `req-unmapped` and `gap-stale` rules.
- Rationale: makes "explicit gap" checkable and keeps closed gaps from lingering.

## R5. Decisions as ADR records
- Decision: `decision` records with context, decision, consequences, status; supersession by link.
- Rationale: Nygard ADR form named in steer 11.8.3.
