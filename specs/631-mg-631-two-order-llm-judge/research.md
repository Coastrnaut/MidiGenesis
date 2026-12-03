# Research: MG-631 Two-order LLM judge

Sources: song-craft register row MG-631 (docs/round5/research/song-craft-register.md; S1117 Zheng et al. 2023,
S1118 Wang et al. 2024, S1119 Shi et al.), research plan EP-10 (docs/lab/engineering-plan.md), prompt kit K7
(docs/lab/prompt-kit/07-pairwise-judge.md), production strategy S7 (docs/lab/production-strategy.md). No new sources
were needed (S1240-S1249 unused).

## R1 Order swap and disagreement handling
- **Decision**: always two requests (A first, B first); the same candidate in both -> winner; both "tie" -> tie;
  anything else -> tie (default) or escalate (opt-in).
- **Rationale**: S1117 reports position bias and recommends swapping positions and counting inconsistent verdicts as
  ties; S1118 shows verdicts change with order; S1119 finds the bias is systematic and larger for close candidates,
  exactly the S7 situation (two candidates of the same song). K7 aggregation rule 2.
- **Alternatives**: single order with randomised position (bias averages out only over many pairs, each decision
  still biased); score-based calibration (S1118 balanced-position calibration) needs scores, K7 asks for a verdict.

## R2 Flip definition and invalid replies
- **Decision**: flip = both replies valid and the mapped picks differ. Invalid replies are counted separately and
  excluded from the flip-rate denominator; flip rate unknown when no valid pairs.
- **Rationale**: mixing format failures into the flip rate would hide the bias signal and penalise format errors
  twice (they already become ties). K7 guard 1/repair: a malformed reply counts as a tie and is logged.
- **Alternatives**: K7's literal "otherwise -> tie (counts as a flip)": kept as the decision (tie) but reported as
  `invalid`, so the reader can add them if wanted.

## R3 Labels
- **Decision**: fresh letter+digit tags per order from FNV-1a(pair id, order, seed), never `A`/`B`, distinct within
  and across the two orders.
- **Rationale**: K7 ("labels are random two-letter tags ... to weaken label bias"); determinism makes recorded runs
  replayable and tests exact.

## R4 Usability threshold
- **Decision**: flip rate <= 0.3 -> usable for selection (configurable `--threshold`).
- **Rationale**: K7 guard 3.

## R5 Durability and the provider path
- **Decision**: reuse the MG-593 event pattern (write-ahead request event per order with SHA-256 request digest and
  provider label; one result event per pair; raw reply only hashed). Real providers enter only as an MG-482
  `ProviderChain` with entry point `pairwise_judge`; the core never constructs providers.
- **Rationale**: Round 3 rules (save prompts before requests, persist outputs before display, never resend uncertain
  requests) and the constitution (offline core, consent/budget/privacy/audit pipeline).
- **Alternatives**: the MG-339 request journal with tasks and candidates: judge verdicts are not candidates or
  proposals; the task lifecycle would add a fake task. Rejected.

## R6 Measuring without spend
- **Decision**: deterministic mock judges (consistent, first_position, second_position, mixed, malformed) and a
  recorded-verdict file reader; every report row carries `mock`.
- **Rationale**: acceptance "flip rate reported per provider on a fixed set; no real spend without an owner cap".
  A real Qwen/Claude measurement later only needs a recorded verdict file or a chain (owner cap required).

## R7 Escalation target
- **Decision**: default `owner`; caller may name a second judge label (e.g. `claude`). Escalation never sends.
- **Rationale**: production strategy S7 (owner picks; Claude tie-break only if budget allows, decided by a person).
