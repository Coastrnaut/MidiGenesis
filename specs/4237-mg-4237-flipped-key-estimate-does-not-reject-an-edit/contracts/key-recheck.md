# Contract: key rule of the brief re-check (MG-4237)

Extends specs/674-mg-674-brief-constraint-re-check-gate/contracts/recheck-and-decisions.md.

## Core

```text
enum class KeyRecheckRule { EstimateV1, ScaleShareV2 };   // names estimate_v1, scale_share_v2
Result<RecheckResult> recheckBriefConstraints(brief, before, after, KeyRecheckRule rule = ScaleShareV2);
Status recheckGate(brief, before, after, KeyRecheckRule rule = ScaleShareV2);
IterationOptions.keyRecheck = ScaleShareV2;   LoopOptions.keyRecheck = ScaleShareV2;
```

- Under `EstimateV1` the result, `message()` and `toJson()` are byte-identical to the MG-674 / MG-1054 behaviour.
- Under `ScaleShareV2` only the key field can differ, and only when the estimate met the asked key before and not after
  (status table in data-model.md). Then `key_check` is set; `warnings` holds one line when the outcome is `warning`.
- Warning text: `the key estimate moved from <before> to <after>, but the declared key <declared> is unchanged and the share
  of note time in <asked> went from <s0> to <s1>; the edit is kept` ("is now the asked key" in place of "is unchanged" when
  the edit declared the asked key; shares with 4 decimals in the text, 6 in key_check).

## Command line

`studio auto run ... [--key-recheck estimate-v1|scale-share-v2]`

- Absent: `scale-share-v2`. Any other value: exit 2, `studio.usage.key_recheck`, nothing written.
- The run's re-check steps (read with `studio auto log`) carry `warning` and `key_check` as in data-model.md; their `reason`
  stays `kept` when nothing broke, and `code` stays `orch.recheck.broken` with the broken ids otherwise.

## Not changed

The key estimate, `scoreVsTargets`, the loop's check step values (`brief.key` in the evaluation still follows the estimate),
selection, the MGL schema and any recorded result.
