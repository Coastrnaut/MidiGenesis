# Protocol: 6-brief plan-quality A/B of the songwriter guide prompt (MG-628)

**Status**: defined, not run

This protocol is fixed before any provider is asked, so that no benefit of the songwriter guide in the plan prompt can
be claimed from a run designed after seeing results. It follows the engineering plan acceptance of EP-18
(docs/lab/engineering-plan.md: a plan-quality A/B is run before claiming benefit) and reuses the shape and briefs of the
MG-625 protocol (specs/625-mg-625-prompt-kit-in-the-product/contracts/ab-protocol.md). Running it needs an
owner-approved spend cap for Claude (MG-642 scope); local Qwen costs no money but runs only with the owner's LM Studio
model. Checked by `scripts/songwriter_guide_ab_check.py` (CTest `docs.songwriter_guide_ab_mg628`).

## Briefs

The six MG-625 briefs (one line each, no artist names), reused so offline baselines and arm-A results are comparable.

| id | brief |
|---|---|
| B1 | A lofi study beat: dusty drums, warm keys, a soft bass line, calm and steady. |
| B2 | Upbeat pop with a catchy chorus that lifts above the verse. |
| B3 | Synthwave night drive: pulsing bass, wide pads, a bright lead hook. |
| B4 | A 3/4 folk waltz with a gentle melody and plucked accompaniment. |
| B5 | A neo-soul ballad with rich 9th and 11th chords and a lazy groove. |
| B6 | A deep house groove with a short vocal-like hook over a steady four-on-the-floor. |

## Arms

- **A (control)**: plan.system v2 with plan.repair v2 (the shipped MG-625 kit prompt; `PlanPromptOptions{}`).
- **B (guide)**: plan.system v3 with plan.repair v2 (`PlanPromptOptions{version = 3}`): the v2 rules, the songwriter
  guide, the MGL model reference and the songwriting rules (theme length, register layout, avoid list).
- Kit enforcement off and local reasoning `low` in both arms, so only the system prompt differs.
- Each arm runs for both providers: Claude (newest Opus as connected, the studio's derived parameters) and local Qwen
  (`qwen/qwen3.8-27b` in LM Studio; temperature 0, seed 7).
- Order: for each provider and brief, A and B run back to back in a randomized order recorded before the run.
- Everything goes through the product planner (`SongSessionPlanner::run`) with its write-ahead records, consent,
  budget reservation and at most one repair turn; nothing is resent automatically.
- The specialist role prompts (role.commentary.system v1 vs v2) are not part of this plan-quality A/B; their optional
  comparison is listed under the owner-capped runs.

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
| kit_advisories | `plan.kit.*` findings of the final plan, by code | `checkLlmPlanReply` advisories |
| theme_loop_match | share of THEMEs whose length equals (or is a whole multiple of) the harmony loop of every section it plays in | plan |
| avoided_engines | uses of the avoid-list engines and of unrealised constructs | plan, `plan.kit.avoid_engine` / `plan.kit.unrealised` |
| bass_floor | lowest BASS REGISTER note at or above E1 (0/1) | plan |
| register_collisions | register collision rate on seeds 1-3 | `analyze` |
| step_share | stepwise share of every melody track on seeds 1-3, against the 0.60-0.75 band | MG-617 whole-melody metrics |
| strong_beat_chord_tones | strong-beat chord-tone share of every melody track on seeds 1-3 | MG-617 / guard facts |
| chorus_peak | chorus peak note above every verse note (0/1) on seeds 1-3 | score |
| gate_pass | hard gate pass on seeds 1-3 and failure reasons (MG-618) | `analyze` |
| system_bytes | bytes of the system prompt sent (arm B is larger by design) | request record |
| tokens | input, output and reasoning tokens reported (unknown stays unknown) | provenance, usage |
| wall_time | seconds from request to outcome | run log |
| usd | Claude cost from reported usage and the published price at run time | provenance, price page |

## Stop rules

- Claude: hard stop at 80% of the owner's cap reserved; finish the current brief offline and report.
- A provider failure, refusal or truncation is recorded as such and never repaired or resent.
- Qwen: a request whose input plus output budget would exceed the loaded context is recorded as a context failure, not
  shortened.
- Stop using a provider arm if three consecutive attempts fail for provider reasons; report the failures.

## Analysis

- Descriptive tables per metric: arm A vs arm B, per provider, with counts out of 6 briefs (and 18 compiles).
- The owner's blind A/B listening of compiled songs (randomized order, key kept outside the listening folder) is the
  only quality judgement; metric differences are reported as guards that moved, not as better music.
- The planner default changes from v2 to v3 only by a separate owner decision after the results and listening.

## Claims

No benefit is claimed for the songwriter guide prompt until this protocol has run with an owner-approved cap and the
results and the owner's listening are recorded. The specialist role prompt v2 ships on the guide's lab evidence only;
no benefit is claimed for it either.

## Owner-capped real runs

Listed separately; none is approved and none has run. Token figures are upper bounds from the request budgets (system
prompt bytes / 4 plus a 500-token brief as input; the 4,096-token plan output budget); USD is computed from reported
usage and the published price at run time, never assumed here: USD = reported input tokens x published input price
per token + reported output tokens x published output price per token, with the price page and its date recorded in
the run provenance. The cap needed for R1/R3 is whatever USD cap the owner approves; this protocol states no amount.

| run | provider | requests | input tokens (upper bound) | output tokens (upper bound) | cap needed | status |
|---|---|---|---|---|---|---|
| R1 | Claude | 12 plan requests (6 briefs x 2 arms) + up to 12 repair turns | 24 x 3,500 | 24 x 4,096 | yes, owner USD cap (MG-642 scope) | not approved |
| R2 | local Qwen | 12 plan requests + up to 12 repair turns | 24 x 3,500 | 24 x 4,096 | no money; owner's LM Studio model and time | not approved |
| R3 | Claude | optional role prompt v1 vs v2 comparison: 5 specialists x 6 briefs x 2 arms (commentary, 400 output tokens each) | 60 x 1,500 | 60 x 400 | yes, owner USD cap | not approved |
| R4 | owner | blind listening of compiled R1/R2 songs (A vs B, seed 1) | none | none | owner time | not approved |

## Pinned prompts

| prompt | version | sha256 |
|---|---|---|
| plan.system | 2 | `675f49586b41180f7045c757a2bd396bf7a7811419ded0674bbf8f9b69c7ae17` |
| plan.system | 3 | `d8d71f15eed309a9f54149f6ab36262041650dc05dc328abed695b501c7c76e3` |
| plan.repair | 2 | `dec69b6852861a8af1d4af58bad63cc710cca98c041a7f39d7c166013334980c` |
| songwriter.guide | 1 | `e7b3109021899f937ef478b51b9ae3120f02bba8c1d7f8647d6f9acbc3e04151` |
| mgl.reference.songwriting | 1 | `3037ce480695aaa82e712dee5f4fe6e1a759d290652fe4229d6814e88d3ee552` |
| composed.plan.system | 2 | `3b25ad193fb90d7b4adf863b4f4d78c0564d3025248a31c76fedbdb384ba6ce5` |
| composed.plan.system | 3 | `6740701bb25dedee8a32d910a994d305c1b409acde6b8cd0d0a67c03050301e6` |

MG-651 (RP-170 P5): the composed pins hash the composition with the MGL model reference replaced by `@MODEL_REFERENCE@`;
the prompt actually sent is identified by this pin together with `kModelReferenceSha256`
(`include/midigenesis/mgl/examples.h`), so a model-reference text edit changes only that constant. The last full-text
pins were v2 `839c54cc2f38b49535c45ea56c1b4ed733110af9078ab9efc9e5e3c6f04d4525` and
v3 `123208318ec18583f67d6ca8507652f925c606126deb0e08250d2eb036111ad8` (mismatch item 23 text).

## Dry run (offline)

`core.songwriter_guide` builds arm A and arm B requests through the same planner with a scripted mock provider (no
provider contacted) and checks that only the system prompt differs between the arms.
