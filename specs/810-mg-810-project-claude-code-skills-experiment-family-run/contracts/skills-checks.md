# Contract: skills and checks (MG-810)

- Skills: `/r6-plan-experiment <Exx>`, `/r6-run-experiment <Exx>`, `/r6-replay-verify <session>`.
- `cmake -DPYTHON=... -DREPO=... -DWORK=... [-DWS=...] -P tests/r6/operator/skills/skills_<lint|commands|cover>.cmake`
  prints findings as `error: <rule>: ...` and ends with `r6_operator_skills_<lint|commands|cover>: OK (...)` or a
  FATAL_ERROR; each also runs its planted copies (SC-003) and requires every planted defect to be reported.
- CTest: governance.r6_operator_skills_lint, governance.r6_operator_skills_commands, governance.r6_operator_skills_cover.
