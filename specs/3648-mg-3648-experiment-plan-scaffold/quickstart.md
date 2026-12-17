# Quickstart: experiment plan scaffold

Prerequisites: a package folder with midigenesis, mg_evidence and the review scripts (MG_BIN_DIR set).

1. Scaffold: `python -I -B %MG_BIN_DIR%/experiment.py scaffold --parent parent.mgchart --step step.mgchart --lead CLAV
   --kit symbolic --mix symbolic --out plan.json`. Expect exit 0 and `"reproduced": true` in the report.
2. Run the plan: `python -I -B %MG_BIN_DIR%/experiment.py plan.json --workspace ws --workers 1`. The row's
   `source_sha256` equals sha256(step.mgchart).
3. Refusals: `--kit none` exits 2 naming the allowed forms; a step that drops a note exits 2 naming lane and section.
4. Automated: `ctest -R core.experiment_scaffold` (scripts/experiments/review/tests/scaffold_test.py) does all of the
   above on the funk-002 dev fixture.
