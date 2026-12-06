# Contract: `evidence.py release`

```text
python -I scripts/experiments/evidence.py release assemble (--bin-root DIR | --dev-bin DIR | --run RUN-DIR)
        [--reproduce-build DIR] [--manuscript FILE] [--root DIR] [--out DIR] [--registry FILE]
python -I scripts/experiments/evidence.py release check [--root DIR] [--release DIR] [--bundle FILE]
```

- Default `--out` / `--release`: docs/lab/engineering/rounds/round6/evidence-release/.
- stdout: one JSON document (sorted keys). `assemble` outcome `assembled`, `assembled_with_findings` or `run_failed`
  (the pipeline produced no bundle); `check` outcome `verified` or `defects`.
- Exit: 0 the command did its job (any verdict); 2 usage (no or two run sources, unknown action); 3 io (run folder,
  bundle, release folder or manifest missing or unreadable); 5 validation (malformed registry, frozen rules differ).
- Writes only into `--out` and out/; never under docs/lab/paper/; no network module; no tag, upload or publication.
- README.md links `claim-table.md`, the reproduce command (`evidence.py reproduce --build-dir <evidence build>`) and
  `cli.md`, and names the evidence source commit, the content root and `of_record`.
