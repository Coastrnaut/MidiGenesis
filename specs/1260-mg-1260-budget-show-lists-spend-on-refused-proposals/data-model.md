# Data model (MG-1260)

- Proposal record (additive fields): `budget_session` (label or empty), `provider_attempts` (array of attempt ids).
- Proposal refusal event `studio.proposal.refused`: proposal record fields plus `refusal` (`ws.service.stale` |
  `ws.merge.locked`) and `base` given.
- Latest decision per proposal: the last of refused | accepted | rejected events; listed iff it is refused.
- Refused-proposal line: `proposal`, `role`, `refusal` (latest code), `refusals` (count), `requests` (attempts),
  `input_tokens`, `output_tokens`, `cost_usd`, `unknown_cost_attempts`.
- Session total: `refused_proposals_total` {proposals, requests, input_tokens, output_tokens, cost_usd,
  unknown_cost_attempts}; each attempt counted once.
