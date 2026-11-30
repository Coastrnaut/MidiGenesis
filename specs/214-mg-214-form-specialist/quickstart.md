# Quickstart: MG-214 Form specialist

```powershell
cmake --build --preset windows-msvc-release --target test_orch_form orchestration_core_check
ctest --preset windows-msvc-release -R "test_orch_form|core.orchestration_standalone"
```

Expected:

- Hand-built scores: an exact copy is a return, a transposed copy with changed notes a development, new material a
  contrast; the scheme reads `A B A`; empty sections are `empty`.
- A `form` intent constraint `A B A` on a score whose third section is new reports a violated return at that section's
  first bar; a mismatched scheme reports one unknown finding.
- No-return, no-contrast, no-climax and early-climax findings appear for their hand-built cases.
- Return candidates restate the reference exactly; contrast candidates stay at similarity <= 0.3; development
  candidates contain a returning bar; the climax candidate leaves one highest-energy section. An independent recount
  shows no change outside the allowed region.
- Unknown device, section, track, same target and reference, polyphonic return reference -> `orch.form.bad_request`;
  locked track or section -> `orch.form.locked`; locked notes survive; proposals stage and approve through MG-202; the
  mock commentary is labelled as a protocol test.

Contract: [contracts/form-api.md](contracts/form-api.md).
