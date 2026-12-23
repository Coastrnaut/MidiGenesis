# Contract: marked defaults in the plan request (MG-1965)

Brief lines of the user turn (first request and repair turns, prompt versions 2..7) with `markDefaults`:

| Value | Person chose it | Line |
|-------|-----------------|------|
| tempo | yes | `Tempo: <bpm> BPM` (unchanged) |
| tempo | no | `Tempo: <bpm> BPM (a default: the person did not choose it, so the plan may set another)` |
| metre | yes | `Metre: <n>/<d>` (unchanged) |
| metre | no | `Metre: <n>/<d> (a default: the person did not choose it, so the plan may set another)` |

Without `markDefaults` (or version 1) the lines are exactly planBriefText's (MG-1288). The line order is unchanged.
Request event: `defaultsMarked: true` when the option was on; nothing otherwise.
Flow record: `plan_defaults: "marked"` for flows created by this build; a resume reads it.
Divergence rule (item 11b, MG-1280 amendment 001) is unchanged.
