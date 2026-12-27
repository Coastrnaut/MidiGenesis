# Contract: online-offer additions (adds to the MG-585 online-offer contract)

`mayContact`, after its existing checks: `offer.disclosure_pending` (another recipient than the one shown last),
`offer.decision_needed` (the one request of an accepted offer was used).
`acknowledgeDisclosure`: `offer.no_disclosure_pending`, `offer.disclosure_stale`.
`sendStarted(target, feature, maxOutputTokens)`: `offer.disclosure_pending`, `offer.decision_needed`,
`offer.feature_mismatch`, `offer.limit_exceeded`.
`offerCloud`: only after Fallback(connection_failed) of a model on this computer, not again after a decline of it.
`answerCloudOffer`: decline, 0 contact; accept, the consent rules unchanged, then one request; `offer.no_offer`.
`OneRequestProvider`: a further or larger request fails with kind policy_refused and the two codes above.
Unchanged: first accept, automatic switch refusal (`offer.switch_refused`), consent order, stored choice, mayAutoResend.
