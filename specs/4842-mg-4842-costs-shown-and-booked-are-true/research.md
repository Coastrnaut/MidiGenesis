# Research: MG-4842

- **How does a failure say that the answer had begun?** Decision: a flag `answerStarted` on the failure, set where the stream reads the error event. The provider sends such an
  event only inside an accepted answer (HTTP 200). Rejected: setting the status to 200 for every kind, because the retry rule reads the status of a server error.
- **Is a broken-off answer billed?** The provider's documentation doesn't say. The amount set aside is kept, as the song's record does already (MG-1134).
- **Prices of Claude Haiku 5.5**: https://platform.claude.com/docs/en/about-claude/pricing, read on 2026-12-25; the figures are in the spec. Above 100,000 prompt tokens
  the whole request costs five times as much. Decision: unknown cost above the limit. Rejected: multiplying the person's price by five, because their price need not be the list price.
- **Where is the limit checked?** In `estimateCost`, which every place uses for one request. `uncachedEquivalentOf` adds up attempt by attempt, so no total of several
  requests is ever compared with the limit.
- **What remains open**: when the estimate before a send is below the limit and the real prompt is above it, the song's record keeps the amount set aside, which is worked out
  at the lower price. The input estimate is MG-1374's; the counter and the audit show the cost of such a request as unknown.
- **Which names are the same model?** The provider's dated names are the short name, a hyphen and eight digits. Rejected: any common beginning, because `claude-x-5` and `claude-x-5-1`
  are different models.
- **Which amount does the plan step show?** `preflightEstimate` of the request the flow would send, rounded up by `costToMicros`: the same two functions as the reservation. A grammar
  for local models isn't part of the estimate, so it can be left out here.
- **Consent of the AI verbs**: its fingerprint covers the text of the question. With "USD" as before the text is unchanged, so stored consents stay valid.
