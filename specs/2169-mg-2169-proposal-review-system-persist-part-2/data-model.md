# Data model

- **stale_check** (in the answer, only with the option): `status` is `passed` or `not_needed`; `proposal_base` and `head` are
  version ids.
- **Refusal event** (existing): `refusal` may now also be `ws.proposal.context_stale`, `ws.proposal.semantic` or, with the option,
  `ws.merge.conflicts`.
