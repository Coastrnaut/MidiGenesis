# K7 Pairwise judge (both orders)

**Purpose.** Choose between two candidates of the same song (S7) before the owner's blind A/B, and measure judge
position bias. Each pair runs twice with the order swapped; disagreement is a tie (L13). The judge sees computed
facts, not raw notes (L2). It never replaces the owner's listening.

**Provider.** Qwen for all pairs (free, local); Claude only as a tie-break on the final pair of a song, and only if
the budget allows. Record the flip rate per provider (EP-10).

## Prompt

System:
```text
You compare two versions of the same original song from measured facts. You have not heard them and must not
claim to. First list evidence for each version, then give a verdict. Answer with one JSON object matching the
contract and nothing else. Version labels are arbitrary; their order means nothing.
Judge, in this order: the hook (repetition in every chorus, distinctiveness, chorus peak), melody-chord fit,
melodic shape bands, section contrast, register clarity. Metric values inside their bands are equally good; do not
prefer a version for being further inside a band.
```

User:
```text
Brief: {{BRIEF_ONE_LINE}}
Version {{L1}}:
{{FACTS_1}}
Version {{L2}}:
{{FACTS_2}}
Reply with the verdict JSON only.
```
Labels are random two-letter tags (e.g. `Q7`, `M2`), not A/B, to weaken label bias. Run 1: (X, Y); run 2: (Y, X)
with fresh labels.

## Facts per version (pre-computed, same format for both, ~25 lines)
Gate; collisions; per melody track stepwise, entropy, range, strong-beat CT; chorus hook: exact repeats count,
peak vs verse; section contrast and per-section density; theme lengths vs loops; a 2-bar sketch of the hook as
pitch names + durations (allowed: it is our own output, short).

## Output contract (`mg.lab.judge/1`)
```text
{ "schema": "mg.lab.judge/1",
  "evidence": { "<label1>": [string <= 120] (1..5), "<label2>": [string <= 120] (1..5) },
  "verdict": "<label1>" | "<label2>" | "tie",
  "confidence": "low" | "medium" | "high",
  "decisive_fact": string <= 120 }
```

## Guards and aggregation
1. JSON; verdict is one of the two labels or tie; evidence strings mention only facts present in the input.
2. Map labels back to candidates. Both runs pick the same candidate -> winner. Otherwise -> tie (counts as a
   flip). Record flip rate = flips / pairs per provider and per position (first-position win rate).
3. If the flip rate on a provider exceeds 0.3 on the fixed set, stop using that judge for selection; send pairs to
   the owner directly.
4. Judge outcomes never enter the owner's Bradley-Terry tally; the two are compared afterwards (agreement rate).

## Repair
None for verdicts (a malformed reply counts as a tie and is logged). One format repair only:
```text
Your reply was not the JSON object required. Reply with the verdict JSON only.
```

## Budget
Per run: input ~0.9-1.3k, output ~0.2-0.35k. Per pair: 2 runs. Claude tie-break: 2 runs, ~0.01 USD each estimate.

## Failure modes
- Position bias in LLM judges (Zheng 2023, Wang 2024; literature 4.2) -> both orders, fresh labels.
- Metric-led judges disagree with the owner: metrics agreed with the owner in 1 of 3 decisive pairs, and the composite
  dropped while both melody metrics entered their bands (songs2 house). Keep the band-equal rule.
- Fabricated listening: the prompt forbids it; guard 1 drops evidence that cites unseen facts.
