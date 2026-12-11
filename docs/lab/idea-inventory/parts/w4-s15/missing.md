# Slice w4-s15: missing and partly done ideas

Source: C20.json, the scout-contra candidate lists and the scout-eval and scout-hci candidate lists (pin f91f77541).

## Reproducibility and archiving

- R-IDEA-21500 (partly done): the X1 census runs in CI; the X8 census, a second machine and toolset, and an audit of CI hash failures are missing.
- R-IDEA-21501 (partly done): the seeded random source uses portable maths, but some generator calls (wave contour, humanise arc) still use the standard library.
- R-IDEA-21504 (partly done): evidence bundle and reproduce commands are ledgered (MG-823/826); no persistent identifier or deposit.
- R-IDEA-21505 (partly done): MIT licence exists; no per-class statement for model output and SoundFonts.
- R-IDEA-21506 (missing): no test that the local Qwen path repeats exactly at temperature 0.
- R-IDEA-21521 (partly done): pinned model ids are recorded (MG-657); small functional probes per model before comparisons are missing.

## Experiment design and statistics

- R-IDEA-21508 (missing): no factorial swap of component, prompt template and metric set over several seeds.
- R-IDEA-21510 (partly done): some provider settings were run once; repeated runs per cell with intervals are needed.
- R-IDEA-21529 (partly done): confidence intervals and TOST exist; prediction intervals for new pieces and Bayes-factor evidence are missing.
- R-IDEA-21530 (partly done): diversity search and selection exist; quality-diversity curves over a swept knob are not reported.
- R-IDEA-21523 (partly done): the amount of ranking pressure (candidates per brief) is not reported beside held-out checks.

## Roles, critique and revision

- R-IDEA-21515, R-IDEA-21537 (missing): no budget-matched single-prompt or single-agent arm against the role split.
- R-IDEA-21514 (missing): the cost of validate-after-generation is not compared with constrained decoding.
- R-IDEA-21517 (partly done): regression counts per revision round and a verdict-only versus itemised-feedback test are missing.
- R-IDEA-21538 (partly done): offline planted-fault recall is ledgered (MG-803); the grounded versus ungrounded critic comparison has no id.
- R-IDEA-21541 (partly done): a critic ablation tool exists (MG-720); no comparison of revision with and without the critique text.

## Traces and failure analysis

- R-IDEA-21507 (partly done): failed attempts keep only an error string; the rejected text (opt-in) is not kept.
- R-IDEA-21540 (partly done): a fault locator exists (MG-763); checkpointed reset-and-edit replay of a role step and a labelled attribution study are missing.

## Persistence

- R-IDEA-21519 (partly done): crash tests cover process kills; failed flush, torn write and failed rename are not fault-injected.

## Musical output and reporting

- R-IDEA-21525 (partly done): humanisation is controllable, but defaults are not tied to style and not presented as a choice rather than a gain.
- R-IDEA-21535 (partly done): no predictability or information-content measure is reported as its own dimension.

## Reference material and rights

- R-IDEA-21533 (missing): the reference material that conditioned each generation is not recorded with the output.
- R-IDEA-21534 (missing): reference items have no datasheet-style origin and licence record.
