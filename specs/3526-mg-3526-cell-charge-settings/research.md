# Research: MG-3526

## R1 Which "bench cell"
- Decision: the factory batch attempt record (MG-3656), the live bench.
- Rationale: it is where per-cell sends are recorded today; older benches are frozen records and must not be rewritten.

## R2 Versioning
- Decision: an added `bench` object with its own schema `mg.bench_cell/1`; the attempt schema name stays.
- Rationale: no existing field or reader changes; "old" is simply "no bench part".
- Alternatives: `mg.factory.attempt/2`: every reader would need a version switch; rejected.

## R3 Billed charge
- Decision: mock 0; cli null ("subscription: not billed per call"); api null ("not reported by the route").
- Rationale: the factory routes report no bill; the CLI's total_cost_usd is an estimate only (owner Q3). Never invent one.

## R4 Before-send state
- Decision: the record written before the send carries bench state stopped, rewritten at the end.
- Rationale: a dead runner leaves a cell that reads as stopped, never as missing fields.
