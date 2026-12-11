# Research pending-a pass (a(i only) rows), 2026-12-11

This mirrors engineering's pending-a pass 001 (review/discovery docs/lab/engineering/idea-inventory/pending-a/), at the PM's request. It was static reading only: no builds, no ids allocated, and no failure recorded that was not observed.

- **Input:** ../a-i-only.tsv, 850 rows over 169 items (kept `a`, with impl not yes).
- **Split:** four groups (r0..r3) of about 212 rows each.
- **Outputs per group:** by-mg-rN.tsv, amendments-rN.tsv (RAM-N-NN) and partial-blocked-rN.tsv, in engineering's columns.

| Group | Rows | Covered | Need amendment (rows) | New drafts | Partial / blocked | Covered-part or undecided |
|---|---|---|---|---|---|---|
| r0 | 213 | 197 (+7 with amendment) | 4 | 9 | 1 | 2 + 3 |
| r1 | 213 | 174 | 38 | 14 | 6 | 1 |
| r2 | 212 | 182 | 29 | 20 | 1 | 1 |
| r3 | 212 | 175 | 30 | 16 | 5 | 6 |
| **total** | **850** | **728 (86%)** | | **59** | **13** | **16** |

**Research decisions:**
- **r0, the 3 undecided RP-190 rows** (R-IDEA-30616, 30618, 8035): they describe the old S/W and B/C study design. specs/rp-190-400-usd-study-design/spec.md:125 marks findings against the old design as not applicable. They stay as history, are not amended, and are not re-bound.
- **Amendments on frozen E-entries:** every one is placed as a product test or a research question beside the protocol, never as a protocol edit.

**Scope calls for the lead:**
- RAM-3-02 (MG-774 reference and licence labels) and RAM-3-11 (MG-1012 frozen-commit rebuild).
- RAM-2-09: MG-1150, or should it be MG-1079?
- MG-1132: its ledger acceptance only, with no spec folder.

Where engineering already covered the same MG and behaviour, the row cites engineering's by-mg-001 line instead of repeating it.

**Lead's scope calls (2026-12-11):** each is recorded in the placement note of its amendment row.
- RAM-3-02: a new b item in export/provenance (nearest DRAFT-04), not an amendment to MG-774.
- RAM-3-11: a new b item that depends on MG-1012. It reads the bin-root manifest only, and runs only after the runs of record.
- RAM-2-09: goes to MG-1150. The refusal is logged through the MG-1079 journal API.
- RAM-1-13: folds in at MG-1132's specify step.
