# Contract: `mg_evidence selfcheck DIR`

Adds to specs/790-mg-790-pipeline-self-check/contracts/selfcheck.md. The printed result and all exit codes stay. What is saved: data-model.md.

Notes on the error output (proposed; the owner approves the wording):

1. `mg_evidence selfcheck: note: the self-check record in this folder belongs to a registered run, so it was kept and nothing in
   the folder was changed. This result is only shown here.`
2. `mg_evidence selfcheck: note: the self-check record in this folder doesn't say whether it belongs to a registered run, so it was
   kept and nothing in the folder was changed. This result is only shown here.`

## Test ids of `evidence.selfcheck_keeps_record`

| Id | What it proves |
|---|---|
| SKR-000 | the made-up root is there |
| SKR-001 | registered record; checks `pre` and `all` with development programs, `post` without: exit 0, and the printed result is the same as that of the same check on a folder without a record |
| SKR-002 | the same: every file unchanged, none added |
| SKR-003 | the same: note 1, once |
| SKR-004 | record that can't be read, without a `mode`, or with an unknown one: as SKR-001 and SKR-002, with note 2 |
| SKR-005 | no record, or one that says `dev` or `none`: the record equals the printed result, no note |
| SKR-006 | the check of the programs writes the observation in the cases of SKR-005 |
| SKR-007 | registered record and `--bin-root`: the record equals the printed result, no note |
