# Research: MG-921

- **Decision**: realise in process with the workspace legacy reader per seed. **Rationale**: it is the call `studio
  snapshot --input PLAN --seed S --engine-mode M` makes, so the score and SMF bytes are the same (checked by the CLI
  test against a real snapshot file). **Alternatives**: spawn studio calls (rejected: the point is to replace them).
- **Decision**: the record in src/analysis. **Rationale**: Qt-free core rule, and the seam-contract held-out guard
  (governance.r6_seam_contract_frozen) restricts which CLI files name the seam report. **Alternatives**: call the
  seams block wrapper from the CLI (rejected: needs a guard allow-list change, a red-team-guarded file).
- **Decision**: sep1 from `cadence_voice_separation`. **Rationale**: the report emits that key; e17 reading
  `voice_separation` is the C21 defect (condition 9 lesson). **Alternatives**: copy the defect (rejected).
- **Decision**: no transition-off comparison, C14 null with reason. **Rationale**: engine modes are default and
  boundary-aware only and no output carries transition_counts. **Alternatives**: false (rejected by C14).
- **Decision**: oracle from e17 through the real studio. **Rationale**: independent expected values (T1) on real
  output (condition 9).
