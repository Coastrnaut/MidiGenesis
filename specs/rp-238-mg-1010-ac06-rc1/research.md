# Research: RP-238

## D1. Billed only from provider exports
- Decision: billed comes only from a released provider usage or billing export; otherwise "uncertain".
- Rationale: R8F06-AC06 negative case "missing charge treated uncertain"; CLAUDE.md "ledger caps are not account balances".
- Alternatives: tokens times a price table as billed (rejected: an estimate; kept only as a labelled estimate column).

## D2. Booked as two figures
- Decision: worst-case booking at request time and the reconciled booking; zero-token refusals keep both.
- Rationale: CLAUDE.md: worst-case bookings of zero-token refusals are corrected in the reconciliation.

## D3. Rows and exclusions from RP-192
- Decision: RP-192's RC1 rows and build ids decide inclusion; P lines and optimised-build runs are excluded by build id.
- Alternatives: a separate run list (rejected: two lists could disagree).

## D4. Never pooled
- Decision: no cross-entry totals; account-level reconciliation stays in RP-192.
