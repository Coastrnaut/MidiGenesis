# Research: MG-505 Revision request

Sources: S893 (new, Wu, Terry & Cai, AI Chains, CHI 2022 / arXiv 2110.01691: inspectable, editable intermediate steps),
S327 (registered, Louie et al. CHI 2020: steering tools that restrict generation to chosen voices and offer alternatives),
S814 (registered, PROV-DM revision), S310 (registered, Amershi et al.: efficient correction), registered data
minimisation and idempotency sources (UK GDPR principle (c); Stripe idempotent requests).

## Decision: two routes, one result type
- Rationale: S327 found that restricting generation to a part of the music and offering alternatives increased control
  and trust; a typed edit gives exact control offline, a request in words delegates. Both produce a child candidate of
  the same task and base (S814 revision), so comparison, ranking and approval treat them alike.

## Decision: show the exact payload and refuse when it changed
- Rationale: S893 reports that exposing intermediate data that users can inspect and edit made LLM work more
  transparent and controllable; the person sees exactly what would be sent (with size and fingerprint) and the send is
  refused if it no longer matches. Data minimisation: only region notes; personal records only when ticked.

## Decision: record intent before sending; never resend silently
- Rationale: an uncertain send may have been processed and charged (idempotency guidance); the person decides.
