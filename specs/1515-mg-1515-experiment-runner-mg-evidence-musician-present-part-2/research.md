# Research: Failed run cause class (MG-1515)

## Class table

- Decision: Outcome first, then words in the failure code; names shared with the batch runner (MG-3668).
- Rationale: it uses the product's own reader and keeps one source of truth.
- Alternatives considered: Provider-specific code tables (change with providers).

## Repair

- Decision: `repair` events and sends with attempt `repair-N`; outcome from the next result after the last repair send.
- Rationale: it uses the product's own reader and keeps one source of truth.
- Alternatives considered: Counting reruns as repairs (a rerun is a new attempt of the same request).
