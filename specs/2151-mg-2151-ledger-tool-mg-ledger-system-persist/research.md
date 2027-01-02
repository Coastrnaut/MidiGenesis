# Research: MG-2151

## R1 Where references live
- Decision: an optional top-level `references` block in the ledger, checked by `validate` only when present.
- Rationale: the artifact named by CAP-0519 is mg_ledger; optional blocks already exist (`backlog`, `path_repins`, validate.cpp ~422-439).
- Alternatives: a separate register file (rejected: a second tool and a second writer).

## R2 Origin fields
- Decision: obtained_from, obtained_how, obtained_on, recorded_by, licence_source (datasheet practice: collection source, date, who recorded, where the licence was read).

## R3 Refusal before write
- Decision: validate arguments before loading for write; a refusal never calls saveLedger, so the file is byte-identical.
