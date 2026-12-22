# Contract: online-offer additions (adds to the MG-585 online-offer contract)
New refusal codes of mayContact: offer.disclosure_pending, offer.feature_mismatch, offer.decision_needed.
sendStarted(target, feature, maxOutputTokens): offer.limit_exceeded above the offer's limit. withdraw clears the pending
disclosure and the once scope.
acknowledgeDisclosure errors: offer.disclosure_stale, offer.no_disclosure_pending.
offerCloud: only after Fallback(connection_failed) of a local target, once per failure after a decline.
answerCloudOffer: decline -> 0 contact; accept -> consent rules unchanged, then exactly one send of the offered feature.
Unchanged: first accept, Automatic switch refusal (offer.switch_refused), consent order, stored choice, mayAutoResend.
