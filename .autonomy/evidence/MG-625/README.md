# MG-625 Prompt kit in the product: evidence

All providers in the tests are scripted mocks (labelled mock). No Claude or LM Studio request was made.

## Acceptance mapping

| Acceptance (autocreator.md MG-625) | Evidence |
|---|---|
| Prompt text is versioned and tested | One catalogue `src/orchestration/prompt_kit.cpp` (19 entries, id + version + purpose + lab source, attribution comment per entry); `core.prompt_kit` pins the SHA-256 of every entry, checks render errors, placeholders and the absence of artist names, URLs and paths |
| Mocked runs show the lint report in the repair turn | `core.prompt_kit_plan`: scripted reply with the bass REGISTER D1..G2 -> repair turn holds `lint.range.role_gate \| 12:1 \| ...`, `required: use REGISTER E1..G2`, `Lint report (MG-619): 1 error, 0 warnings`; a reply with no MGL gets the full `plan.llm.no_mgl` line and "No lint report" |
| 6-brief plan-quality A/B defined as a runnable protocol | `specs/625-mg-625-prompt-kit-in-the-product/contracts/ab-protocol.md` (status "defined, not run"); checked by `docs.prompt_kit_ab_mg625` and `docs.prompt_kit_ab_negative` (`scripts/prompt_kit_ab_check.py`, 12/12 mutations detected) |
| Plan, melody, critic prompts upgraded | plan.system v2 (HARMONY, BASS, REGISTER, loop-length and register layout, 8-16-bar sections, avoid list), plan.repair v2; melody.hooks v2 with chord and chord tones per beat and a strong-beat guard (>= 0.9); critic.mgl_diff (MGL diffs citing tool facts, at most 3 changes, no listening claims) |
| Album bible, track list and pairwise judge prompts | album.bible, album.tracklist, judge.pairwise (system, user, repair) with request builders; judge run 2 swaps order with fresh labels |
| Reasoning budget / no-think for local Qwen | `StructuredRequest::reasoning` ("" model default, off, low, medium, high); default `low` for the plan stage; local body maps levels to `reasoning_effort` and off to `chat_template_kwargs.enable_thinking=false`; invalid values refused with `compatible.reasoning_invalid` before sending (`test_prompt_kit_local_body`) |

Justification of the default `low` (spec Clarifications, research.md R4): the P1 pilot (docs/lab/p1/RESULTS.md, F-P1-3)
found Qwen spending 94% of its output on reasoning (4-14 minutes per plan) while the plan is checked deterministically; `low`
keeps some reasoning for the plan structure; `off` stays available, and "model default" sends no field.

## Prompt versions and SHA-256 hashes

| id | v | sha256 |
|---|---|---|
| plan.system | 1 | 89179adc288f70af44bec5c387f99a6ceed1a7e37768f8c367db680a3e5b82d9 |
| plan.system | 2 | 675f49586b41180f7045c757a2bd396bf7a7811419ded0674bbf8f9b69c7ae17 |
| plan.repair | 1 | 31d64cba3b4c771aed5dc704e213185de5c58856656b486c00c1e955f5ef1edf |
| plan.repair | 2 | dec69b6852861a8af1d4af58bad63cc710cca98c041a7f39d7c166013334980c |
| melody.hooks.system | 1 | 456d055be199263bd743cb41a4eef4a9aba7fb02cb3802fce8aeb17d856441ba |
| melody.hooks.system | 2 | 7963bc861dfca0427617ca0072f4e73d9a1178a161713e8ac587b9cfad31a718 |
| melody.hooks.user | 2 | 0bfcf911aad532655620961baeb24d49fe344ec50f568d1f35a8f49ad76bf003 |
| critic.mgl_diff.system | 1 | 494a900c8825ae96e8135f0a17b9d78414c1479b1edd8af829562e8bcd2947b5 |
| critic.mgl_diff.user | 1 | 009e569759533d96f5fffb35baeefcb2dde8becf22cf4846be6390b739a72703 |
| critic.mgl_diff.repair | 1 | fe0b87e108cfeb702ea89c62244b5e87a28cd629d5110610940ce2484a6f3be0 |
| album.bible.system | 1 | 4dee5fd3d1843be4c67754dd4f7ce89ead8ec785108287de765a1ecea8e6658c |
| album.bible.user | 1 | 157745a39fa9b868bfb33d3513e0df57f159bd3a7343690612c52ead8c658daf |
| album.bible.repair | 1 | 77e87dda0f1420f6d06e7d52e538f6bb75c60a48fe2c266c4cc9a17304453993 |
| album.tracklist.system | 1 | 3a054c8e10c99fba1c2f1f0e2be327b77b1bc739cce922433f946c61a67179c3 |
| album.tracklist.user | 1 | 53ab5b28c2d418ec8c023390c4d72303abefae362cec750665bbce3ca940c9a2 |
| album.tracklist.repair | 1 | 5a30458932cc5c8456b28be24b0abde903dff73e7eee500913802d319afb3368 |
| judge.pairwise.system | 1 | e25c131160fa0717b59d0ea6183f71b8fcc8d6ae1ecec28c138d3a88d5b0f43e |
| judge.pairwise.user | 1 | 0177a657ae44a6323935443f92cf4eaa1cdf795dc68ebb32febc705bec0e76f1 |
| judge.pairwise.format_repair | 1 | ecbaca6ea8389e738b15212ddb7ceda6cd3769182cec66e6489595f84b16d524 |

## Changed hashes (FR-015)

- Default plan request: now plan.system v2 plus the model reference and `reasoning: low`, so new plan requests have a
  different `llmPlanRequestDigest` and audit `requestHash` than MG-593 requests. `PlanPromptOptions{version = 1}` and the
  old `llmPlanRequest` signature reproduce the MG-593 request byte for byte (system, user and repair text copied from
  git 8a9ba0a9 into `core.prompt_kit_plan`); stored MG-593/MG-624 records keep their digests (`reasoning` is hashed
  only when set, `hint` serialized only when non-empty).
- Melody hook request: system and user text moved from the MG-202 JSON brief (kept as melody.hooks.system v1) to v2,
  so provider hook request hashes change. Offline melody output is unchanged.
- Critic: a new diff request only when `CriticOptions::planMgl` is set and a provider is given; the critic report JSON
  is unchanged otherwise (`diff` and `diffReasons` only when requested).
- No historical fixture hash changed.

## Tests

After merging main (3079c809), clean rebuild (0 compiler warnings or errors in both trees):
- Release targeted suite: 99/99 passed (ctest-release-after-merge.log): core.prompt_kit, core.prompt_kit_plan,
  test_prompt_kit_local_body, docs.prompt_kit_ab_mg625, docs.prompt_kit_ab_negative (12/12 mutations), and the
  regression suites core.llm_song_plan, core.refused_plan, core.ai_song_flow, core.specialist_roles, core.role_tool_*,
  core.orchestration_standalone, test_orch_*, test_ai_song_flow, test_refused_plan_*, test_local_compatible,
  test_claude_messages, test_llm_client, test_privacy_payload, test_audit*, test_provider_*, real_validation tests.
- governance and docs: 105/105 passed (ctest-governance-docs.log).
- Core release (Qt-free): 13/13 passed (ctest-core-release-after-merge.log).
- Red phase: red-phase.log.

## Limitations

- Forwarding of `reasoning_effort` and `chat_template_kwargs` by LM Studio to the Qwen chat template is not verified
  against a running server (no provider calls); only the request body is tested.
- The A/B protocol is defined, not run; no benefit of the kit prompt is claimed. Running it needs an owner-approved
  Claude cap (MG-642 scope).
- Kit enforcement (`plan.kit.*` as refusal reasons) is off by default; kit findings are advisories. Lint errors of a
  model reply go to the repair turn.
- Album and judge builders are catalogue entries with request builders; wiring them into an album flow is later
  Round 5 work (album layer MG-629 and successors).
