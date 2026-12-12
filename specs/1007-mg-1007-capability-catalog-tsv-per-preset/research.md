# Research: MG-1007

## R1 Registration file for taxonomy and origin
- Decision: the census `registration` cell is `file:line < file:line ...` (innermost first, `<src>/` placeholder). The
  key is the first element whose file is not under `<src>/cmake/` (helper functions such as mg_add_repo_check), with
  `<src>/` stripped. Unresolved or outside chains give an empty key (only name patterns can match).
- Alternatives: last (outermost) element, always tests/CMakeLists.txt; rejected (no information).

## R2 Taxonomy seed
- Decision: registration-folder rows for the current folders (tests/qt, tests/core, tests/cli, tests/mgl, tests/mcp,
  tests/workspace, tests/governance, tests/repo_check, tests/evidence, tests/r6/*, tests/r7/*, ...) plus root
  `tests/<area>.cmake` files; each row is a draft for review. Unmapped rows are allowed and reported.

## R3 Honesty flags
- Decision: `will-fail` when census will_fail is yes/true/1/on; `disabled` likewise for disabled; `may-skip` when
  skip_regex or skip_return_code is non-empty; `retry` when a command token is `until-pass` or starts `until-pass:`,
  or the name is in the known-flaky list. Honest denominator = registrations minus retry rows.

## R4 Previous catalog
- Decision: the catalog TSV starts with `# schema mg.capability_catalog/1`; a previous file without it is exit 2.
  Rows keyed by (name, config, platform).

## R5 Test honesty of the driver
- Decision: the driver test is judged by exit code (no pass pattern), so test-honesty needs no reason.
