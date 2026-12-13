# Two-order pairwise judge (MG-631)

When two candidate versions of a song are close, a language-model judge can prefer whichever version it is shown
first. This position bias is documented for LLM judges in general (song-craft register sources S1117-S1119). It has
not been measured for music yet. MidiGenesis therefore never asks a judge only once:

- every pair is asked twice, once with version A first and once with version B first, each time with fresh arbitrary
  labels (two-character tags such as `Q7`, never `A`/`B`);
- if both answers pick the same version, that version wins; if both say tie, the result is a tie;
- any other combination is a **flip** and becomes a **tie** (default) or, with the escalate policy, an
  **escalation** that names who decides next (the owner by default). An escalation never sends anything by itself;
- a reply that is not the verdict object (`mg.lab.judge/1`, see the prompt kit K7 in
  `docs/lab/prompt-kit/07-pairwise-judge.md` (research/paper, 4dfaf356b)) is counted as **invalid**, becomes a tie (or escalation) and is never
  repaired by guessing.

The judge only sees precomputed facts about each version, never the notes, and is told it has not heard them. It
does not change the song: it creates no revision, candidate or proposal.

## Flip rate per provider

```text
midigenesis judge flip --set SET.json (--mock KIND[,KIND...] | --verdicts FILE.jsonl)
                       [--policy tie|escalate] [--escalate-to NAME] [--threshold X] [--seed N] [--text]
```

- `--set`: a fixed evaluation set (`mg.judge.set/1`, up to 500 pairs). The repository ships the synthetic set
  `tests/fixtures/judge/fixed-set.json` (8 pairs, facts written for the tests, no real songs).
- `--mock`: deterministic test judges, `consistent`, `first_position`, `second_position`, `mixed`, `malformed` or
  `all`. They run through the same durable two-order judge as a real provider, in an in-memory workspace.
- `--verdicts`: replies recorded earlier (`mg.judge.verdicts/1`, one JSON object per line with provider, `mock`,
  pair, order, labels and the reply text). Every line must state `mock`.
- Output: one JSON report (`mg.judge.flip/1`) or, with `--text`, one line per provider. A row gives pairs, valid
  pairs, flips, ties, escalations, winners, invalid and failed requests, the **flip rate** (flips divided by the pairs
  with two valid replies; `unknown` when there are none), the **first-position rate** (how often a decisive verdict
  picked the version shown first) and **usable** (flip rate known and at most 0.3, the K7 threshold).

The command never contacts a model. Rows marked `mock=true` are test judges or synthetic recordings, not model
results. Rows from real providers are marked nondeterministic.

On the shipped set the mock judges give: `consistent` flip rate 0.000; `first_position` and `second_position` 1.000
with a tie on all 8 pairs; `mixed` 0.500; `malformed` 8 invalid and flip rate unknown.

## Real judges (Claude, local Qwen)

A real judge is the studio's provider chain built for the `pairwise_judge` entry point. Each request goes through
validation, audit, privacy, the budget reservation and the consent gate. Each request is recorded in the song
workspace before it is sent (`judge.pair.request`, with the request's SHA-256). The decision is recorded before it
is shown (`judge.pair.result`). Raw replies are not stored: only their hash and the parsed verdict are kept. A
request whose result was never recorded (for example after a crash) is shown as uncertain. It is never resent
automatically: the pair is refused until the person abandons that attempt.

Measuring a real flip rate costs provider budget. That needs an owner-approved cap, and none is part of this
feature, so no real flip rate has been measured. To measure one later, run the fixed set with a capped
`pairwise_judge` chain (local Qwen for every pair; Claude only as a tie-break the person chooses), record the replies
as `mg.judge.verdicts/1` lines with `"mock": false`, and run `judge flip --verdicts`.

## Related

- Research proposal EP-10: `docs/lab/engineering-plan.md`; production strategy stage S7: `docs/lab/production-strategy.md`.
- Specification: `specs/631-mg-631-two-order-llm-judge/`.
