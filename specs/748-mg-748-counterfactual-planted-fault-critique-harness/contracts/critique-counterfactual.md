# Contract: `studio critique counterfactual` (MG-748)

```
midigenesis_ws studio critique counterfactual --input <song.mgl> [--classes c1,c2] [--sizes 2,8]
    [--arms critic@0.10,critic@0.15,critic@0.25,guard,diagnose,mock] [--song-id ID] [--mapping FILE] [--seed N] --json
```

Result (`mg.critique.counterfactual/1`), exit 0:

| field | meaning |
|-------|---------|
| schema | `mg.critique.counterfactual/1` |
| outcome | `scored` (every requested pair scored) or `incomplete` (some pair skipped) |
| song | --song-id, default `song` |
| seed | the seed used (default 0) |
| fault_list_version | 1 |
| mapping_sha256 | sha256 of the mapping table used |
| classes, sizes, arms | the requested lists, frozen order |
| pairs | PairResult list in (class, size) order |
| summaries | ArmSummary list in arm order |
| cost_usd | 0 |
| basis | `support and sensitivity of located findings to planted faults; not musical judgement` |

Errors (R6-061): `studio.usage.critique_counterfactual` 2 (unknown class, size or arm, no song; positional words get
the shared `studio.usage.params` 2);
`studio.io.mapping` 3; `studio.validation.mapping_changed` 5; song errors keep their codes (3, 4, 5).
Read-only; never commits; no clock, path or machine data in the result.
