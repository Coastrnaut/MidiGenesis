# Research: MG-1221

- **Decision**: one record per line (JSONL), the same shape as `mg_real_run`'s run logs and MG-1212's loop record.
  **Rationale**: producers append per cell; no rewrite of a whole file. **Alternatives**: one JSON array (rejected:
  append-unfriendly).
- **Decision**: isolation flag names follow research v2 §3 one key per item (`tools_off` ... `disallowed_tools`).
  **Rationale**: Q8 asks for the v2 flags per cell; one key per item makes a missing item nameable. **Alternatives**: the
  raw argv only (rejected: presence of each item could not be checked without parsing CLI syntax).
- **Decision**: cannot-match minimum = the four v2 §4 known differences. **Rationale**: v2 says they are stated in every
  write-up with CLI cells. **Alternatives**: the full gap-analysis list (rejected: several items depend on group A's flag
  probe and may change).
- **Decision**: refusal at the first defect, exit 7 (refused), no report. **Rationale**: matches token-bound and other
  mg_evidence input refusals (MG-1023 table).
- **Decision**: `evidence.py` unchanged. **Rationale**: CLAUDE.md keeps experiment Python short; the check is C++.
