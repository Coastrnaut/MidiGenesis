# Research: MG-1121

## R1 Outline census form
- Decision: keys only (claim, reason, E-number, citekey, locator), from the base file.
- Rationale: the plan names "claim ids, reason ids and evidence keys with locators"; finding wording is research's.
- Alternatives: whole-file hash (rejected: forbids any research edit); count-only (rejected: a swap keeps counts).

## R2 Final-set check timing
- Decision: register DISABLED until research's last wave.
- Rationale: the merge is multi-wave; the outline census and record hashes are the per-wave guard.
- Alternatives: per-wave lists (rejected: churn).

## R3 Landing order
- Decision: per wave, blocked only by the D1-D6 feature whose reader the wave removes.
- Rationale: the plan says engineering lands "once D1-D6 are done for the files they block".
