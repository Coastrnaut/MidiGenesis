# Research: MG-1618

- Decision: extend the MG-1603 `round_trip` mode. Rationale: the ledger names that test; a second test name would not count. Alternative:
  a new mode with its own name (rejected).
- Decision: hand-written two-part score. Rationale: the export never writes rest-only parts (package.cpp:424), so only a foreign-style
  score reaches the import guard. Alternative: editing the exported XML (rejected: fragile).
- Decision: no product change. Rationale: the guard exists (musicxml_import.cpp:528); if a check fails on main, the fix goes in this
  feature.
