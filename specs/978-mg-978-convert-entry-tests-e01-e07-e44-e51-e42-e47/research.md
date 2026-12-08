# Research: MG-978 conversion decisions

R1-R7 of MG-976 (`specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43/research.md`) apply unchanged: one C++
program per entry (T1), kit-built run folders (O10), real-shaped fixtures on D inputs registered for regeneration, the
constant-override rule (override file; speed-only uses the registered value; behaviour via planted inputs; else residual),
the raise-record comparison (type name declared), dry runs as runner subprocesses under the Qt guard (T4), and the OK/FAIL
lines. Entry-specific decisions:

## R8. E44 strict census keys and labels (C29)
- Decision: real-shaped validity fixtures with `--engine-family` captured on tests/fixtures/album songs plus the four
  committed validity-matrix fixtures (D rows, unchanged); planted P cells drop `own_engine`, `fallbacks` or `notes_sha256`
  (exit 5); two planted families give the two labels ("collapsed to fallback" when fallback rows account for the cells,
  "kept declared (no own-engine pick)" otherwise).
- Rationale: C29 items 1-2 and the lead ruling; MG-939 classes only the whole object, so the inner keys are required only
  when it is present (Clarifications).
- Alternatives: making `engine_family` required (rejected: changes the default path, which T3 pins byte-identical).

## R9. E44 "default output byte-identical"
- Decision: a new exact check compares a pinned default-path validity fixture with the pinned no-option fixture over the
  fields both carry; no old assertion exists (old test has none), so it is added, never mapped from an old line.

## R10. E51 kappa and the blind reference
- Decision: planted agreement tables reach analyze through recorded theory-check and reference-findings files; pe = 1 and
  no-pairs tables give 1.0 and null (NaN cleaned) in result.json and per-rule.json; disagreements.json is not cleaned, as
  in the old code. The blind reference is a recorded reference-findings file without vl.range findings.
- Rationale: lead ruling (old == new); MG-940 records reference findings as listed run files.

## R11. E42 classes P and I
- Decision: class P fixtures are the old test's plan_text bytes, pinned by sha256 to the old commit in the fixture manifest
  (`old_commit`, `old_sha256`); result-level fields compared only by `mg_evidence equiv`. Class I output goes to
  `out/r7-equiv/e42/` with per-record identical/different only; the converted test asserts the file has only those two
  verdict values and no numeric field, and plants a registered-mode run of the step that must be refused.
- Rationale: lead M4 rulings (ROSTER 2026-12-07); no class I value may reach a committed file.

## R12. E42 dry-run bounds
- Decision: the dry run runs all 24 briefs on the mock provider with RESAMPLES overridden (BRIEFS is not overridable in
  MG-941); if that exceeds the 900 s timeout at implement, the gap (a BRIEFS test override) goes to the lead.

## R13. E51 temp_leak listing
- Decision: research.r6_e51 keeps its name and stays in `_mg_temp_leak_tests`; the converted program creates its work
  folder under the harness work dir and removes it on exit (Session cleanup), so `governance.temp_leak` keeps passing.

## R14. Residual T4 files
- Decision: residual_e44.py (result-schema validation through the retained validator, registry family lookup through
  multiplicity_registry.json and freeze.load) and residual_e47.py (`freeze.result_p_problems`), each printing
  `residual_eNN: OK checks=<n>`; constants only via `entry describe`.
