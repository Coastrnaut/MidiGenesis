# Contract: `experiment.py scaffold`

```text
python -I -B PACKAGE/experiment.py scaffold --parent P.mgchart --step S.mgchart --lead CODE --kit K --mix M --out PLAN.json
    [--parent-midi P.mid] [--dialect funk] [--weights NAME] [--lead-section N] [--id step] [--question TEXT]
    [--no-verify] [--max-wait SECONDS]
midigenesis experiment scaffold ...   (same arguments, through the CLI launcher)
```

- K and M: a 64-hex lowercase sha256 or `symbolic`; anything else → exit 2, message lists the allowed forms, no file.
- `--out` must not exist (the plan is written once); its folder must exist.
- Exit 0: reproduced true, or `--no-verify`. Exit 3: reproduced false or null. Exit 2: usage error or refusal
  (`scaffold: BASS section 3 has 12 notes in the parent and 11 in the step; indexed edits cannot add or remove notes,
  use a lane replace`; `scaffold: the step equals its parent`; `scaffold: section count differs (10 vs 9)`;
  `scaffold: 4097 changed notes exceed the 4096-edit limit`).
- stdout: one JSON report (data-model.md); errors on stderr as `{"error": "..."}` like the runner.
- The runner accepts a top-level `"$fields"` object in any plan and ignores it.
