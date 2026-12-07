# Contract: `studio lab seam-table`

```
studio lab seam-table --input PLAN.mgl --seeds S1,S2,... --mode default|boundary-aware [--json]
```

Envelope mg.studio.cli/1; `result` as data-model.md.

| exit | code | when |
|---|---|---|
| 0 | | records printed |
| 2 | studio.usage.input / .input_format / .seeds / .mode | missing or wrong option |
| 3 | studio.io.input | plan unreadable |
| 5 | studio.validation.plan | the plan does not compile at a seed |
| 1 | | internal error |

Side effect read; base revision none; offline; writes no file; no clock, host or directory in the result.
