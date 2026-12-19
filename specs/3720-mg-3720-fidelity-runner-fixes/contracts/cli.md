# Contract: mg_evidence fidelity-run / fidelity-report (MG-3720 changes)

```text
mg_evidence fidelity-run --members <members.tsv|members.json> --members-sha256 <hex> --midigenesis <exe>
    [--import-command <subcommand>] [--set-b-dialect funk|industrial] [--stage-timeout SECONDS] --out-dir <dir>
    [--jobs N] [--overwrite]
mg_evidence fidelity-report --rows <rows.tsv> --run <run.json> --members <members.tsv|members.json> --out <report.json>
    [--overwrite]
```

Product calls: `EXE midi-export IN --dialect D --out OUT` and `EXE <import-command> IN --dialect D --out OUT`.

Exit codes: 0 done; 2 usage (bad `--set-b-dialect` or `--stage-timeout`); 5 `evidence.validation.runner_fault` (missing
dialect, probe failure, a stage that cannot start, members.json mismatch), nothing or only run.json written as stated in
the spec.
