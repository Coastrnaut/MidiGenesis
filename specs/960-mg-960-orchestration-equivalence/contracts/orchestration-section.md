# Contract: orchestration section and its check (MG-960)

## File

docs/lab/engineering/rounds/round7/equivalence/orchestration.md, LF, UTF-8.

First non-heading line: `Section status: in-progress` or `Section status: complete`.

Per row, in order O1..O9:

```text
### O<n> <title>
- **Features**: MG-...
- **Inputs**: <input> (<class>); ...         class in D, S, P, I-intermediate
- **Compared**: <files>
- **Revisions**: old <rev>, new <rev>
- **Fields**: identical N, within tolerance N, different N
- **Verdict**: pass | pending | different | deviation (<deviation-log row>)

| Planted case | Old | New | Match |
```

Required sections (`## ` headings): `Inputs and registration`, `Record identity (rule 5.3)`, `Volatile fields`,
`Required and optional keys (condition 10)`, `Old raises (condition 5)`, `Proposed path-map rows`, `Research checks at merge`.

## Check `governance.r7_equivalence_report`

`cmake -DROOT=<repo> -DWORK=<dir> -P tests/governance/r7/equivalence_report_test.cmake`

- Runs the rules on the repository section, then on each planted copy in
  tests/governance/r7/equivalence_report/planted/ (each must give at least one problem).
- Problem lines: `FAIL <file>: <row or section>: <reason>`.
- OK line `r7_equivalence_report: OK (9 rows, 5 planted)` only when the repository section has no problem and every
  planted copy produced a problem.
- Rules: rows O1..O9 once each, in order; each row has every field line; verdict in the allowed set; inputs with an
  allowed class; `pass` needs planted rows >= the row minimum (O5 and O9: the counts listed in the row) and all `yes`;
  `deviation` names a row; status `complete` with a `pending` row is a problem; required sections present; identity
  table rows carry two different hex commit ids; the text `r6-holdout` or `holdout-backup` anywhere is a problem.
- Holdout text: the script builds the forbidden strings from parts (`r6-` + `holdout`, `holdout-` + `backup`) at run
  time; the committed planted copy `holdout.md` carries the token `@HOLDOUT@`, which the script replaces in a copy under
  WORK before checking it. No committed file contains the joined path text (MG-966 name check).
- Exit: 0 on OK; non-zero with FAIL lines otherwise. No build target, Python, git or network.
