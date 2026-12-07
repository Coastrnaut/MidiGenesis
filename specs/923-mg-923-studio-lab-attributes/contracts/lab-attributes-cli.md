# Contract: `studio lab attributes`

```
studio lab attributes --brief FILE --score SONG --mode e56|e57|e63 [--plan PLAN.mgl] [--prompt-id ID] [--json]
```

Envelope mg.studio.cli/1; `result` as data-model.md. Exit codes:

| exit | code | when |
|---|---|---|
| 0 | | verdicts printed |
| 2 | studio.usage.mode / .score / .brief / .plan / .prompt_id | missing or wrong option |
| 3 | studio.io.brief / studio.io.plan | unreadable or too large file |
| 4 | studio.parse.brief | brief is not JSON |
| 5 | studio.validation.lab.brief / .lab.prompt_id / .plan / .lab.attributes.* | wrong content |
| 1 | | internal error |

Side effect read; base revision none; offline; no clock, host or directory in the result.
