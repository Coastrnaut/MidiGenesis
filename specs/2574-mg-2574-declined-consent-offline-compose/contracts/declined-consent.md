# Contract: declined consent (MG-2574)

- Policy: `fallback(FallbackReason::ConsentDeclined)`; `fallbackReasonId` = `consent_declined`; contact refused afterwards
  (`mayContact` not allowed) until the person accepts again.
- Studio route unavailable text: "network use was not allowed, so nothing was sent; choose Continue offline to compose
  with the built-in planner now".
- Song flow: status contains that text; Continue offline visible; offline plan provenance `source == offline`,
  `fallbackReason` = that text.
- Counters in the journey: model-list requests 0, provider chains 0, plan request events 0, consent grants 0.
