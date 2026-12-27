# Research: MG-1829

- Decision: sniff in `cmdImport`, not in `readLegacy`'s Mgl branch. Rationale: studio commands treat `.json` as an MGL plan and branch on it
  (studio_core.cpp:1002, 1121; studio_lab.cpp:551); switching the format inside the reader would change them. Alternative: inside the reader
  (rejected).
- Decision: read with `compositionFromJson`, the reader of the canonical score. Rationale: export writes `toJson(score)`; the pair is the
  repository's own round trip. Alternative: write an MGL plan on export (rejected: changes the export contract).
- Decision: exit 2 for `ws.import.score`. Rationale: the ledger names exit 2; the operator can act (re-export or choose another file), like
  `ws.import.format`. Alternative: exit 5 validation (rejected: contradicts the AC).
