# Research: MG-571 Release readiness gate

No new external source (feature map rationale): the gate aggregates the project's own recorded evidence. Inputs read:
the ledger (MG-006 schema), MG-301 final reconciliation rules, MG-551 `gate-manifest.json`, MG-570 gate evidence
reports, MG-299 packaging review (OD-1..OD-5), `docs/round3/migration.md` amendments.

## D1 Areas are fixed, explicit ID lists

- Decision: a constant table of areas with ID ranges taken from autocreator.md section 8 phases and the lead brief.
- Rationale: reviewable and testable; a dynamic phase lookup would silently move features between areas.
- Alternatives: derive from the ledger `phase` field (phases do not map one to one onto the readiness concerns).

## D2 Status precedence no-go > pending > hold > go

- Decision: one failed feature or blocking finding makes the area no-go even while others are pending.
- Rationale: the acceptance forbids claims without evidence; a known failure must not be hidden behind "pending".
- Alternatives: pending first (hides known failures).

## D3 Owner sub-gates are a separate list

- Decision: real-validation sub-gates never change an area status; they are listed per area and in total.
- Rationale: engineering readiness and owner validation are different questions; mixing them would either block
  forever on optional owner checks or, worse, count them as done.

## D4 Performance blockers and CI verdict are blocking findings

- Decision: MG-551 manifest blockers (reference host missing, missed targets, 1M import row) and a non-verified newest
  MG-570 verdict make their areas no-go.
- Rationale: MG-551 passed its regression rule, but the design targets are not met; a readiness "go" would read as a
  performance claim.

## D5 Release decision is a constant HOLD

- Decision: the tool has no input that can change the release decision.
- Rationale: OD-4 (2026-11-30, reaffirmed 2026-12-01); only the owner can lift it, outside automation.
