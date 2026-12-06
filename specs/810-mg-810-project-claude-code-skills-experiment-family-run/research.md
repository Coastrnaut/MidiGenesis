# Research: MG-810

- Decision: families defined by the runbook files (seven), coverage checked against the registry at run time.
  Rationale: evidence_registry.json has no family field; the plan entry forbids fixed id ranges. Alternatives: a family
  field in the registry (changes MG-786's pre-built schema, another slot's files).
- Decision: grouping (reversible): recorded-llm-plans E13 E56 E57 E58 E59 E63; pipeline-provenance E01 E07 E08 E15 E26
  E39 E46; plan-adherence E02 E03 E17 E42 E65; production-album E11 E29 E31 E32; tool-safety E06 E14 E34 E35 E36 E60;
  metric-validity E04 E05 E09 E10 E41 E43 E44 E64; critique-theory-mgl E47 E48 E49 E50 E51 E52 (42 entries).
- Decision: reuse studio.py's own tables and `studio_request` for parsing. Rationale: one source of truth, as the
  replay re-validation does (MG-740). Alternative: re-implement parsing in CMake (drifts).
- Decision: runbook commands are the wrapper's (`op plan`, `op run`, `op verify --chain --schema`, `op replay`, `op
  report`, `op status`); studio commands only as read-only examples (`studio info`). Basis: Yang et al. 2024
  (arXiv:2405.15793, interface documentation changes agent success); Pineau et al. 2021 (arXiv:2003.12206, complete,
  runnable procedures).
- Decision: MG-786 is a pre-build: the checks read whatever registry is on the branch; when MG-786 passes after the
  MG-769 freeze nothing here changes (divergence note in the ledger).
