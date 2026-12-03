# Research decisions: RP-129 (C12 node)

## D1 Final wording
- **Decision**: one sentence: caller-side budget reservation, per-role shares, at-most-once dispatch and explicit stop
  reasons can make the spend and incompleteness of LLM calls bounded and visible; a predictability gain for LLM music
  tools is not measured.
- **Alternatives**: original "can improve operational predictability" (rejected: implies a measured gain).

## D2 Warrant
- **Decision**: "C12, because LLM costs are large, heterogeneous and not bounded by the model (R1), per-consumer
  shares insulate consumers (R2), an uncertain failure leaves execution unknown so blind resend can bill twice (R3),
  and bounded runs return partial results whose status must be reported (R4); together, caller-side limits, records
  and stop reasons are what make spend and incompleteness knowable in advance or afterwards."

## D3 Strongest counterargument
- **Decision**: the C12 register entry (provider limits and cheaper models may give most of the predictability; strict
  caps and no-resend cost completion and availability; idempotent retry is safe). It would weaken R1, R2 and R3.
  Response: concession on the trade-off (caps and no-resend lower throughput; caps rarely bind for strong models);
  rebuttal on scope (provider limits are per call or per account, not per project or role; the cited LLM work offers
  no idempotency guarantee for billable calls, and a manual resend stays possible).

## D4 Experiments
- **Decision**: X1-X7 use no network, no provider and no spend (experiments.md §2), so none tests C12. X4 (stale,
  locked and invalid edits refused with state unchanged, 80/80 per class, 8/8 workspaces) is cited only as a substrate
  property: uncertain or invalid work is refused rather than applied silently. Exploratory §4 observations (1.21 USD
  for two Claude songs; Qwen reasoning 94% of output) are cited, labelled exploratory, as cost heterogeneity (R1).

## D5 Edges
- **Decision**: qualifies C04, C05, C06 (P3 role, tool and revision calls spend budget; "C10-C12 bound the cost of
  P3"); depends on C09 (record-before-dispatch needs durable versioned state); depends on C11 (one provider-neutral
  layer applies the same caps to local and remote providers); depends on C10 (budget checks run in the same consent and boundary pipeline; analyze A-finding: "related to" is not a contract relation).
  All proposed, for the lead's thesis step.

## D6 Provisional links
- **Decision**: statements using merged links awaiting re-review say "(pending re-review)" and also cite at least one
  counted link; the R2 statement relies on counted Waldspurger and Weihl and Sheng et al.
