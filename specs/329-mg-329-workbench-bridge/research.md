# Research: MG-329 Workbench bridge

Sources: S523 (RFC 9110 section 13.1.1 If-Match). Note: docs/round3/research/mg-329-workbench-bridge.md.

- Decision: acceptance is conditional on two exact values: the base token the preview was computed against and the
  content hash of the previewed candidate. Rationale: S523 - a state-changing request conditional on the exact current
  representation (strong comparison) prevents lost updates; nothing is performed when the condition fails. Here the
  candidate hash also guarantees the approved music is the auditioned music. Alternative: re-run the proposal at
  approval time (rejected: could differ from what was heard).
- Decision: persist the candidate as an agent revision on a draft branch before showing it as available.
  Rationale: autocreator.md section 5 commit protocol step 2; MG-322 already refuses agent commits to main.
  Alternative: keep previews in memory (rejected: lost on close; not durable).
- Decision: reuse `wb::preview` unchanged. Rationale: no regressions; one implementation of proposal semantics.
