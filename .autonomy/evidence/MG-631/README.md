# MG-631 Two-order LLM judge: evidence

Source: branch feat/mg-631-two-order-judge on top of 924c01fb (main at start), uncommitted tree
as committed with this evidence. Host: Windows x64, MSVC (VS 18), Release and Qt-free core-release builds only (lead
gate and CI build Debug). No Debug build in the slot.

All judges in this evidence are deterministic mocks (makeMockJudge, ai::ScriptedModelProvider) or synthetic
recorded verdicts labelled `"mock": true`. No model was contacted, no provider budget was spent, and no number
here is a real Claude or Qwen flip rate.

| Log | What | Result |
|---|---|---|
| red-phase.log | targeted tests against the stub implementation | 5 of 7 failed (expected; the 2 negative CLI tests pass) |
| ctest-release-targeted.log | core.pairwise_judge, cli.judge_flip_* (5), test_pairwise_judge_chain | 7/7 passed |
| ctest-core-release.log | Qt-free core-release: core.pairwise_judge, cli.judge_flip_*, core.llm_song_plan, core.standalone, core.orchestration_headers | 9/9 passed |
| ctest-release-regression.log | provider factory, entry points, shell parity, provider integration gate, llm_song_plan, ai_song_flow, all cli.* | 137/137 passed |
| ctest-governance-docs.log | ^(governance\|docs)\. | 103/103 passed |
| cli-demo.log | `midigenesis judge flip` on the fixed set (mocks, escalate policy, recorded verdicts, bad set) | as below |

Acceptance:
- Mocked judges produce a tie on disagreement: first_position and second_position mocks give a tie on 8/8 pairs
  (flip rate 1.000); with --policy escalate, 8 escalations naming the owner and exactly 16 requests (none to the
  escalation target). A consistent mock gives 8 winners and flip rate 0.000; mixed 0.500; malformed 8 invalid and
  flip rate unknown (never 0).
- Flip rate per provider on a fixed set: tests/fixtures/judge/fixed-set.json (8 synthetic pairs); one row per
  provider with mock label and usable flag (threshold 0.3, K7 guard 3); non-mock rows are marked nondeterministic.
- No real spend: the CLI and the core never construct a provider; real judges only through a ProviderChain for the
  new `pairwise_judge` entry point (test_pairwise_judge_chain: consent gate, budget, persistent budget, persistent
  audit layers; 2 reservations and 2 audit rows per pair; without consent nothing reaches the adapter).
- Durability (core.pairwise_judge): request event durable before each send, result before return, provider failure
  stops the pair, an uncertain attempt is refused (orch.judge.uncertain) until the person abandons it, read-only
  refused before any request, the song head is unchanged, raw replies and prompts are not stored.
- Scale: 500 pairs (1000 mock requests through the durable judge, memory store) in 0.409 s (plan goal < 2 s).

Limitations: mocks only; real flip rates for Qwen and Claude remain unmeasured until an owner-approved cap; the fixed
set's facts are synthetic text, not computed from songs; there is no studio UI (CLI and core API only).

Post-merge (main merged into the branch, Release and core-release rebuilt clean, /W4 /WX):
- ctest-release-postmerge.log: targeted judge tests plus provider factory, entry points, shell parity, llm_song_plan: 11/11 passed.
- ctest-core-release-postmerge.log: core.pairwise_judge, cli.judge_flip_*, core.llm_song_plan: 7/7 passed.
- Spec Kit converge appended one LOW item (T021: CLI `--text` and `pairs_in_set` documented in the contract), done.
