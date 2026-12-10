# Implementation Plan: Doc-dependent critical checks to typed data, IA catalogue (MG-1021)

**Branch**: `round8/mg-1018-1022-resources` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1021-mg-1021-doc-dependent-critical-checks-move/spec.md`

## Summary

In tools/repo_check/checks/ia_catalogue.cpp: `planFeatures` (prose headings of round4-plan.md) is replaced by
`round4Features`, which reads `.autonomy/ledger.json` (typed JSON, read only) and returns the ids `MG-n` of the feature
list with `round4.baseline_count < n <= round5.baseline_count`; a missing or malformed ledger or missing counts adds
`DEFECT input ledger: ...`. The feature defect becomes `DEFECT feature <id>: moved_by '<v>' is not a Round 4 feature
recorded in .autonomy/ledger.json`. The `stale_md` rule runs only with a new `--docs-view` option (with `--write-md`
still re-rendering); without it the check never opens the docs view. New CTest `docs.ia_catalogue_view` (batch
r6-268.cmake) runs `ia-catalogue --docs-view`. Planted cases: the plant writes a ledger fixture instead of the plan;
`stale_markdown` uses `--docs-view`; new cases `editorial_plan_reworded`, `editorial_plan_absent`,
`editorial_view_renamed` (pass, exit 0), `ledger_missing` (DEFECT input ledger) and the field-reason check on
`feature`. Disposition rows of the two governance tests updated.

## Technical Context

**Language/Version**: C++20 (mg_repo_check), CMake registration.
**Primary Dependencies**: repo_check `Io`, `ux_json` PJ parser.
**Storage**: reads `.autonomy/ledger.json` (about 10 MB; parse once).
**Testing**: governance.ia_catalogue, governance.ia_catalogue_negative (self-test, now 37 planted cases),
docs.ia_catalogue_view (new), governance.r8_dispositions, governance.r6_repo_check_batch_parity (registration list).
**Constraints**: no product change; the ledger is never written; the real catalogue verdict unchanged.
**Scale/Scope**: one check file, one batch file, two dispositions rows, a parity record if the batch parity test lists
registrations.

## Constitution Check

Principle V (planted negatives, independent typed oracle), VII (records not rewritten; ledger read only), C++ tooling
rule: PASS. Post-design: PASS.

## Project Structure

```text
tools/repo_check/checks/ia_catalogue.cpp          # feature rule from the ledger, --docs-view, planted cases
tests/repo_check/batches/r6-268.cmake             # docs.ia_catalogue_view registration
tests/repo_check/parity/r6-268.json               # docs.ia_catalogue_view added to the ia-catalogue tests list
tests/governance/dispositions.json                # two rows updated
```

## Complexity Tracking

None.

## Plan skill record

The plan artifacts were first written at the plan step (commit c8bd7ed0f) without invoking `/speckit-plan`; the skill
was invoked afterwards over the same artifacts (setup_plan.py not re-run, so plan.md was not reset to the template).
Re-check: no NEEDS CLARIFICATION; Technical Context, Constitution Check (pre and post design: PASS), research.md,
data-model.md, contracts/assertion-map.md and quickstart.md present and consistent with the implemented change; the
parity record line above made definite. No other change.
