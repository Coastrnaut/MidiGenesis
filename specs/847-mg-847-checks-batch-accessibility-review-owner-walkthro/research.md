# Research: MG-847 checks batch

- Decision: no Python harness to fold. Rationale: `git grep` for the three script names under tests/ finds only the CMake
  registrations; the scripts carry their own self-tests. Alternatives: none.
- Decision: reuse MG-844 `ux_json` for manifests. Rationale: byte-compatible `json.dumps(indent=2, ensure_ascii=False)`
  and insertion order already proven there. Alternative: mg_core Json (sorted keys, different output) rejected.
- Decision: std::regex ECMAScript for the scripts' patterns plus a hand-written sentence splitter for the lookbehind.
  Rationale: portable, already used by other checks. Alternative: hand-written matchers for every pattern (more code).
- Decision: process start (dry-run plan, capture) in a `cmake -P` driver. Rationale: owner portable rule and MG-844
  precedent (ux_inventory_driver.cmake). Alternative: std::system (no timeout, shell-dependent) rejected.
- Decision: drop the registry snapshot of the capture. Rationale: `reg.exe` is Windows-only; the tool already isolates
  settings. Alternative: keep a Python capture helper (violates "no harness stays in Python").
- Decision: private copy of CLAIMS/NEG_RE in the two dependent Python checks. Rationale: MG-844 precedent; keeps their
  verdicts without editing them beyond the import.
