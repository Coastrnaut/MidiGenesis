# Contract: key rule of the brief re-check (MG-4237)

Extends specs/674-mg-674-brief-constraint-re-check-gate/contracts/recheck-and-decisions.md.

## Core

```text
enum class KeyRecheckRule { EstimateV1, ScaleShareV2 };   // names estimate_v1, scale_share_v2
std::optional<KeyRecheckRule> keyRecheckRuleFromFlag(flag);   // "estimate-v1" | "scale-share-v2", else nullopt
Result<RecheckResult> recheckBriefConstraints(brief, before, after, KeyRecheckRule rule = EstimateV1);
Status recheckGate(brief, before, after, KeyRecheckRule rule = EstimateV1);
IterationOptions.keyRecheck = EstimateV1;   LoopOptions.keyRecheck = EstimateV1;
ArmOptions.keyRecheck = EstimateV1;         composer::AlbumRunOptions.keyRecheck = EstimateV1;
RecheckResult.hint, LoopStep.hint, ArmRound.hint, AlbumRun.keyHints   // never serialised (FR-012)
```

- Every default is `EstimateV1` (research and lead, 2026-12-22), so a caller that names no rule, and every recorded
  experiment script, gets today's result and record. The studio window (album loop panel) and every new factory or song
  plan that uses this re-check name `ScaleShareV2`.
- The panel keeps the options of its last run readable (`AlbumLoopPanel::runOptions()`), so a test judges a run by them (FR-013).
- A record names the rule only when the new one is used (`key_check.rule`); **a record without `key_check` means
  `estimate_v1`**.

- Under `EstimateV1` the result, `message()` and `toJson()` are byte-identical to the MG-674 / MG-1054 behaviour. When the
  key field is the only broken field and `ScaleShareV2` would have kept it, `hint` (not serialised) holds: `the edit was
  refused only because the key estimate left <asked>, while the declared key held and the share of note time in the asked
  scale did not fall; --key-recheck scale-share-v2 keeps such an edit with a warning`.
- Under `ScaleShareV2` only the key field can differ, and only when the estimate met the asked key before and not after
  (status table in data-model.md). Then `key_check` is set; `warnings` holds one line when the outcome is `warning`.
- Warning text: `the key estimate moved from <before> to <after>, but the declared key <declared> is unchanged and the share
  of note time in <asked> went from <s0> to <s1>; the edit is kept` ("is now the asked key" in place of "is unchanged" when
  the edit declared the asked key; shares with 4 decimals in the text, 6 in key_check).

## Command line

`studio auto run|album|revise ... [--key-recheck estimate-v1|scale-share-v2]`

- Absent: `estimate-v1`; a run without the option is byte-identical to one with `--key-recheck estimate-v1`. Any other
  value: exit 2, `studio.usage.key_recheck`, nothing written. `auto album` passes the rule to every track loop, `auto
  revise` to the re-check of every round (the round's `recheck` object gains `key_check`/`warnings` as above).
- Under `estimate-v1`, every hint of the run is one standard-error line `note: <prefix><hint>`, printed once, with the
  prefix `iteration N: ` (run), `round N: ` (revise) or `<track id>: ` (album). It is never in the JSON answer (its
  `warnings` included; E29, E31 and E32 store and hash the answer) and never in the run's log, steps, arm record or album
  record: under the old rule the answer is byte for byte what the code before MG-4237 gives.
- The run's re-check steps (read with `studio auto log`) carry `warning` and `key_check` as in data-model.md; their `reason`
  stays `kept` when nothing broke, and `code` stays `orch.recheck.broken` with the broken ids otherwise.

## Not changed

The key estimate, `scoreVsTargets`, the loop's check step values (`brief.key` in the evaluation still follows the estimate),
selection, the MGL schema and any recorded result. Known limit: the loop's selection still compares its own `brief.key`
check, which follows the estimate, so an edit kept by the re-check can still lose the selection.
