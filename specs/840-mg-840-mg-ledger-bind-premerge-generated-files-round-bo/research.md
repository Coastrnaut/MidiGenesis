# Research: MG-840

- Decision: extend mg_ledger (tools/ledger) with separate source files per command family.
  Rationale: MG-837..839 established the ordered JSON, Python formatting and git helpers; reusing them keeps byte parity.
  Alternatives: a second program (duplicates helpers), Python wrappers (owner rule: C++ first).
- Decision: differential `cmake -P` drivers that run both tools on separate scratch copies.
  Rationale: the established MG-837 harness pattern; portable (execute_process, file(SHA256), string(JSON)).
  Alternatives: golden files only (lose the live oracle while the Python tools exist).
- Decision: premerge elapsed seconds masked in comparisons. Rationale: wall-clock time differs run to run.
- Decision: keep ledger.py, round6_bootstrap.py, speckit_feature.py, premerge_check.py for now (plan A1-A3).
  Rationale: kept importers and live callers outside this feature's files; deleting them would break the
  running process. Alternatives: delete and edit agent_slot.ps1, prompts.md and five checks (outside scope/ownership).
- Decision: Spec Kit template scripts stay Python and are started by bind. Rationale: `.specify/` is Spec Kit's code.
- Decision: processes started through the existing popen helper (process.cpp), generalised to any program.
  Rationale: C++20 has no process API; popen is in every C library, no OS header needed.
