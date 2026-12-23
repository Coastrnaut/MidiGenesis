# Contract: campaign resume and check (MG-1322)

## kit run (changed, additive)

```
mg_evidence kit run --plan FILE --run-dir DIR [--environment FILE] [--studio EXE] [--pins FILE] [--mock-replies DIR]
                    [--resume [--rerun-interrupted]]
```

- `--rerun-interrupted` needs `--resume` (else exit 2). Modes offline_development, mock, replay: each eligible
  interrupted cell (data-model.md) runs once more as attempt 2. paid, local_model: exit 7
  `evidence.kit.rerun_not_allowed`, nothing written. A rerun whose preparation fails gets one `failed` line (attempt 2) and
  is not started, now or later. Without the option: unchanged.
- Result `mg.kit.result/1` unchanged in shape; `by_status` counts the last status per cell as today.

## kit campaign-check (new)

```
mg_evidence kit campaign-check --run-dir DIR [--out FILE] [--json]
```

Read-only; starts no program; no network. Exit 0 pass, 7 fail (codes C1..C8), 3 malformed, 2 usage. Text output: one
line `campaign pass: <planned> cells, one result each` or `campaign fail: <codes>` plus one line per reason.
