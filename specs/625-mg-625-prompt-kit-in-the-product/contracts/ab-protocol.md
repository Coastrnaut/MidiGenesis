# Protocol: 6-brief plan-quality A/B of the prompt kit (MG-625)

**Status**: defined, not run

This protocol is fixed before any provider is asked, so that no benefit of the kit plan prompt can be claimed from a
run designed after seeing results. It adapts the lab test protocol (docs/lab/prompt-kit/test-protocol.md, P2 arm (c))
and the engineering plan acceptance of EP-23 (docs/lab/engineering-plan.md). Running it needs an owner-approved spend
cap for Claude (MG-642 scope); local Qwen costs no money but runs only with the owner's LM Studio model. Checked by
`scripts/prompt_kit_ab_check.py` (CTest `docs.prompt_kit_ab_mg625`).

## Briefs

The six lab trial briefs (one line each, no artist names), reused so offline baselines exist.

| id | brief |
|---|---|
| B1 | A lofi study beat: dusty drums, warm keys, a soft bass line, calm and steady. |
| B2 | Upbeat pop with a catchy chorus that lifts above the verse. |
| B3 | Synthwave night drive: pulsing bass, wide pads, a bright lead hook. |
| B4 | A 3/4 folk waltz with a gentle melody and plucked accompaniment. |
| B5 | A neo-soul ballad with rich 9th and 11th chords and a lazy groove. |
| B6 | A deep house groove with a short vocal-like hook over a steady four-on-the-floor. |

## Arms

- **A (control)**: plan.system v1 with plan.repair v1 (the MG-593 prompt; `PlanPromptOptions{version = 1}`).
- **B (kit)**: plan.system v2 with plan.repair v2 and the lint report in the repair turn (`PlanPromptOptions{}`;
  kit enforcement off, as shipped).
- Each arm runs for both providers: Claude (newest Opus as connected, the studio's derived parameters) and local Qwen
  (`qwen/qwen3.8-27b` in LM Studio; temperature 0, seed 7; reasoning `low` in both arms so only the prompt differs; a
  separate reasoning sub-study compares `low`, `off` and model default on arm B only, wall time and reasoning tokens).
- Order: for each provider and brief, A and B run back to back in a randomized order recorded before the run.
- Everything goes through the product planner (`SongSessionPlanner::run`) with its write-ahead records, consent,
  budget reservation and at most one repair turn; nothing is resent automatically.

## Seeds

Seeds 1, 2 and 3 for every compile of an accepted plan (`midigenesis mgl compile --seed N`), the same for both arms.

## Metrics

Metrics are guards, not quality verdicts. Per brief, arm, provider (and seed where compiled):

| id | definition | source |
|---|---|---|
| accepted_first | plan proposed without a repair turn (0/1) | planner outcome, repairTurns |
| accepted_after_repair | plan proposed after the one repair turn (0/1) | planner outcome |
| refused | attempt refused (0/1) and its reason codes | planner outcome |
| lint_errors | MG-619 lint errors of the final plan | `midigenesis mgl validate --lint` |
| lint_warnings | MG-619 lint warnings of the final plan | `mgl validate --lint` |
| kit_advisories | `plan.kit.*` findings of the final plan, by code | `checkLlmPlanReply` advisories |
| has_bass_harmony_lead | the plan has a BASS track, a HARMONY and a LEAD (each 0/1) | plan |
| register_coverage | share of non-drum tracks with REGISTER | plan |
| section_lengths | share of sections 8-16 bars (4 for intro/outro) and divisible by their loop | plan |
| compile_ok | compile succeeds on seeds 1-3 | `mgl compile` |
| gate_pass | hard gate pass on seeds 1-3 and failure reasons (MG-618) | `analyze` |
| register_collisions | register collision rate on seeds 1-3 | `analyze` |
| length_vs_brief | total seconds vs the brief's target length | plan + tempo |
| tokens | input, output and reasoning tokens reported (unknown stays unknown) | provenance, usage |
| wall_time | seconds from request to outcome | run log |
| usd | Claude cost from reported usage and the published price | provenance, price page |

## Stop rules

- Claude: hard stop at 80% of the owner's cap reserved; finish the current brief offline and report.
- A provider failure, refusal or truncation is recorded as such and never repaired or resent.
- Stop using a provider arm if three consecutive attempts fail for provider reasons; report the failures.

## Analysis

- Descriptive tables per metric: arm A vs arm B, per provider, with counts out of 6 briefs (and 18 compiles).
- The owner's blind A/B listening of compiled songs (randomized order, key kept outside the listening folder) is the
  only quality judgement; metric differences are reported as guards that moved, not as better music.

## Claims

No benefit is claimed for the kit prompt until this protocol has run with an owner-approved cap and the results and
the owner's listening are recorded. The shipped default (arm B) rests on the pilot evidence (F-P1-4) and the lint and
kit checks only.

## Pinned prompts

| prompt | version | sha256 |
|---|---|---|
| plan.system | 1 | `89179adc288f70af44bec5c387f99a6ceed1a7e37768f8c367db680a3e5b82d9` |
| plan.system | 2 | `675f49586b41180f7045c757a2bd396bf7a7811419ded0674bbf8f9b69c7ae17` |
| plan.repair | 1 | `31d64cba3b4c771aed5dc704e213185de5c58856656b486c00c1e955f5ef1edf` |
| plan.repair | 2 | `dec69b6852861a8af1d4af58bad63cc710cca98c041a7f39d7c166013334980c` |

## Dry run (offline)

`core.prompt_kit_plan` drives arms A and B with scripted mock replies through the same planner (no provider contacted)
to show that both arms build, record and repair as specified.
