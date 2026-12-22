# Data model: MG-1291 (session state only, never stored)
SendDisclosure {destination, model, feature, retentionSummary, retentionFacts[], retentionSource, retentionCheckedOn, uncertainty}
CloudOffer {reasonId:"connection_failed", disclosure:SendDisclosure, maxOutputTokens:int}
Policy additions: pendingDisclosure (target+destination | none), onceScope {target, destination, feature, used:bool} | none,
offerOpen:bool, declined failure ids.
States: switch -> pending -> acknowledged (contact allowed). Fallback(connection_failed, local) -> offer open ->
declined (0 sends) | accepted (once scope, 1 send, then decision_needed).
