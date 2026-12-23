# Research: MG-1965

## R1 - Where the mark goes
- Decision: a request-only brief text (planRequestBriefText(draft, options)) that equals planBriefText when the option is off.
- Rationale: planBriefText is also the stored session brief and a size check input (plan_editing.cpp); changing it would
  change stored songs.
- Alternatives: change planBriefText (rejected: stored text changes); a separate user-turn paragraph (rejected: the value
  would still be missing from the brief lines).

## R2 - Default of the option
- Decision: off in the library; `studio song create` sets it for new flows.
- Rationale: new-songs-only rule; prompt pins (tests/fixtures/pins-manifest.json) and the registered-run client stay as
  they are.

## R3 - Stored marker
- Decision: request event field `defaultsMarked: true` only when on; flow record field `plan_defaults: "marked"`.
- Rationale: readers ignore unknown fields; absence = old behaviour.

## R4 - Line words
- Decision: "Tempo: 120 BPM (a default: the person did not choose it, so the plan may set another)" and the same for Metre.
- Rationale: names the value, says who chose it (nobody) and that it may change; true under both unstated-value rules.
