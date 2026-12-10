# Research: MG-1022

- Decision: required options, not defaults under resources/. Rationale: the files are research data owned by the
  caller; a resource default would only move the implicit dependency. Alternative: resources/research/inputs.json
  (rejected), environment variables (rejected: implicit).
- Decision: `studio.usage.input_missing`, exit 2, checked first. Rationale: the studio maps `studio.usage.*` to 2;
  refusing first keeps "no file opened" true and testable.
- Decision: historical mode (old command lines) is F46/MG-1042: a kit definition records the explicit inputs per run.
  Frozen RC1 binaries keep their behaviour; the paid-run records cite those binaries, so nothing historical changes.
- Decision: the docs-reads check scans 7 named files for `"docs/` literals (F42 widens it). Rationale: bounded scope,
  zero false positives on today's tree after the change.
- Risk: captured help JSON under tests/evidence/entries/* (e32, e47, e48, e52) records the old command schemas. They are
  recorded evidence of earlier runs and are compared only by their own entry tests against stored captures; implement
  must run those tests and, if any compares with the live help, record it as a finding instead of rewriting the capture.
- Risk: command-catalog and parity goldens drift; lead regenerates on main.
