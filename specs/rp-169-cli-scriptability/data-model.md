# Data model: RP-169

- ProbeStep: name, argv (binary names without paths), exit (int), stdout_json (bool), stdout_first, stderr_first. Stored in out/eng-support/rp169/probe.json; plus byte_identity {pair: bool}.
- Capability: id, status (pin | main | missing | runner), evidence (probe step name, or main source file), json (yes/no/n/a), exit_doc (doc path or "no"), studio_form (yes/no), contract row id, covering R6 ids (or `uncovered`).
- ExperimentStep: experiment id (E01..E65, 42 ids), kind (load|generate|mgl|replay|metrics|instrument|export|compare|record), capabilities [Capability id]; status = worst of its capabilities (missing < main < pin; runner rows only runner).
- ContractRow: id, syntax, JSON fields, exit codes, determinism flags, R6 ids or `uncovered`.
Validation: every experiment has >= 3 steps; every pin capability cites a probe step with exit 0; every missing/main capability has a contract row.
