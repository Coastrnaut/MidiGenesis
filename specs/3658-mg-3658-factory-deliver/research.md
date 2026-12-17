# Research: MG-3658

- R1 Naming and versions: the harness `clean` and `deliver` rules (read, not copied). Decision: same rule; versions from 2.
- R2 Index rows: the harness `add_to_index` (header by name, line ending from the file, BOM kept, no duplicate path).
  Decision: same, with an arm column when present (safety review AC-5).
- R3 Print store: the harness saved prints only for delivered songs (`finish`). Decision: same, plus a refusal for a
  different print under the same number (owner decision 200, "fingerprints.json duplicate check").
- R4 Preview: deferred to a later drop; the harness rendered after delivery and never delayed it.
