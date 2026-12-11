# Part d-round6-docs: missing and partly-done ideas

Scope: docs/lab/round6 experiments-r6.md, round6-plan.md, inventory.md, paper-code-mismatches.md, power-recheck.md,
experiments-path-map.md and e17-transition-variants/, read at commit 58868b246. Row ids refer to ideas.tsv.

## LLM-arm comparisons with no ledger id (missing)
- R-IDEA-4115 three-arm study (LLM writes MGL vs notes directly vs checked direct notes) and R-IDEA-4122
  training-free realiser vs checked LLM-only route: the core "why a plan language" contrasts. No arm exists in code.
- R-IDEA-4131 single-agent baseline, R-IDEA-4132 uncoordinated roles, R-IDEA-4134 plan-adherence ablation: the
  three controls that would separate the plan from the role split (RQ04). None is an entry or an id.
- R-IDEA-4155 quantisation spread and R-IDEA-4156 locality arm for local Qwen: need live local runs and an owner cap.
- R-IDEA-4128 role-rhythm ablation (shared role context for drums and bass): no code hook or id.

## LLM-arm comparisons with an offline half only (partly done)
- R-IDEA-4116 prose-to-targets (offline parser in E42), R-IDEA-4117 repair vs resample (offline in E29),
  R-IDEA-4136 seeded-fault diagnosis (offline in E47), R-IDEA-4135 concurrent role edits (scripted principals in E06):
  the offline arm is ledgered; the LLM arm is only an optional extension.

## Measurement extensions (missing or partly done)
- R-IDEA-4109 third-party reader for exports and R-IDEA-4145 MusicXML structure audit: E07 dropped MusicXML, so
  export claims rest on in-house readers only.
- R-IDEA-4112 OS packet capture: E15 polls endpoints instead; a capture would back the offline claim at OS level.
- R-IDEA-4110 cross-machine and cross-compiler determinism and R-IDEA-4146 second-machine archive transfer: E01 and
  MG-567 cover one machine; three-platform CI exists but no cross-machine hash census.
- R-IDEA-4111 real power-cut arm: MG-351 covers process kills and simulated I/O only.
- R-IDEA-4148 merge conflict rate on draft branches and R-IDEA-4160 conflicting-objective pools of 64: the commands
  exist; no experiment measures them.
- R-IDEA-4164 screen base-rate audit of LLM-planned outputs: no entry.

## Partial code items
- R-IDEA-4143 rebase-on-stale: candidate rebase exists, but workspace commits still refuse every stale base.
- R-IDEA-4139 style-band diagnosis: MG-661 bands exist, but localization still uses the song median, and no
  homogenisation test exists.
- R-IDEA-4137 supported-diagnosis rule: a critique checker exists, but there is no tool-result-id citation rule or
  uncited count.
- R-IDEA-4158 per-role budget share check: cap-hit counters exist, but the share check is missing.
- R-IDEA-4125 corpus-computed bands: bands come from published sources only.
- R-IDEA-4176 portable math: done for some engines; other generator files still call the C library.
- R-IDEA-4127 soft genre tempo: the code is fixed, but the MG-215 spec wording is not.
- R-IDEA-4130 C18 paper update: the album layer has shipped, but the paper status is not confirmed in this file.

## Plan items still pending in the ledger (partly done)
- R-IDEA-4001, 4070 and the theme rows 4077-4104 are partly done only because their experiment runs or pack features
  (MG-770..MG-827, as listed in each row) are still pending; their instruments have passed.
