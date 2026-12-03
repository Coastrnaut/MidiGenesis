# Research: Evidence C11-R3 (RP-080)

No NEEDS CLARIFICATION remained after clarify. Decisions:

## D1 Candidate set
- **Decision**: Record 0 scout candidates for C11-R3 after listing all eight `candidates/scout-*` folders (only
  `scout-llm/C11-R1.json`, `scout-llm/C11-R2.json` and `scout-contra/C11.json` exist for C11; their targets are R1/R2).
- **Alternatives**: Run new searches for latency evidence (rejected: 3/2 met; listed as a gap for the lead).

## D2 Directness labels
- **Decision**: Compare `lit/C11.json` C11-R3 `directness` with the matrix (FrugalGPT direct, Kapoor direct, Hybrid LLM
  indirect); they already agree, so log the check and change nothing.

## D3 Hash check
- **Decision**: Recompute sha256 of the three cached PDFs in `docs/pdf/` and compare with `cache_sha256`; a mismatch is
  logged and escalated to the lead (the link stays counted until the lead's re-review).

## D4 Argument note
- **Decision**: The current note (revised by the review-fix pass) already says per-call cost records are needed and
  latency is recorded descriptively, and concedes HELM and Petrov. If CoIn is merged into C11-R3 `contrary`, add a
  short clause: provider-reported hidden reasoning tokens cannot be verified by the client (CoIn; Tran and Kiela), so
  cost records state their source. Keep <= 4 sentences.
- **Alternatives**: Rewrite the whole note (rejected: unchanged parts already pass the review).
