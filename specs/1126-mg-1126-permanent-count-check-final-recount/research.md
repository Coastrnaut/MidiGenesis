# Research: MG-1126

## R1 Gating before the final total
- Decision: ratchet file holding the latest record's total.
- Rationale: the test protects against growth from day one and becomes the 39 cap at the end.
- Alternatives: DISABLED until the end (rejected: no protection); fixed 39 now (rejected: fails every gate until the waves finish).

## R2 Counting rule v1 versus MG-1053's tool
- Decision: adopt the tool's wider document definition and narrow v1's folder-wide exemptions (R02, R13) as rule v2.
- Rationale: R8F44-AC02 forbids hidden exemptions; MG-1053 already rejects whole-folder rules.
- Alternatives: keep v1 (rejected: `tests/**` would hide moved prose).

## R3 File list
- Decision: tracked list built by the CTest driver; the tool stays process-free.
- Rationale: counting rule scope is tracked paths; MG-1053's "starts no process" property is kept.
