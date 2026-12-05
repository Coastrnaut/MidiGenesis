# Contract: mg_repo_check subcommands of batch R6-280

Common: `mg_repo_check <subcommand> [--root DIR] [--files FILE] [--self-test] [args]`; exit 0 pass, 1 defects, 2 usage
or unusable input. `--self-test` runs the subcommand's planted cases.

| Subcommand | Arguments | Success line | Replaces |
|---|---|---|---|
| metric-validity-table | `[check\|write]` (default check) | `metric validity table: OK (<n> metrics, <c> checked, <l> literature-only, <u> unchecked; <k> self-checks detected)` / `metric validity table: wrote docs/lab/engineering/rounds/round6/metric-validity.md (<n> metrics)` | scripts/metric_validity_table.py |
| role-toolsets-doc | `check\|write --table FILE [--doc PATH]` | `role toolsets doc: OK` / `wrote <doc>` | scripts/role_toolsets_doc.py |
| daw-reaper-reports | `RUN_ROOT\|RUN_DIR [--write]` | `daw_reaper_reports: OK` (root) / `reaper reports: files=... unexplained_disagreements=0 ...` (run) | scripts/daw/reaper_report_compare.py |
| daw-ableton-reports | `RUN_ROOT\|RUN_DIR [--write]` | `daw_ableton_reports: OK` (root) / `ableton reports: files=... unexplained_disagreements=0` (run) | scripts/daw/ableton_report_compare.py |

Defect wording is verbatim from the Python scripts (see plan.md Design). CTest names: governance.r6_metric_validity_table,
core.role_toolsets_doc (via tests/repo_check/drivers/r6-280-role-toolsets.cmake), governance.daw_reaper_reports,
governance.daw_ableton_reports.
