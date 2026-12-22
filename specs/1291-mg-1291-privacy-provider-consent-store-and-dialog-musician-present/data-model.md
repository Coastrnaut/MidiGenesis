# Data model: MG-1291 (session state only, never stored)

ProviderTarget {name, kind, remote, model, destination}
SendDisclosure {provider, destination, model, feature, retention, uncertainty}
CloudOffer {cloud:ProviderTarget, disclosure:SendDisclosure, maxOutputTokens:int}
Policy: shown (recipient | none), open offer (CloudOffer | none), one-request scope (CloudOffer + used | none), the
announcement count at the last decline.
Window: the consent key of the last recipient (ConsentStore, in memory).
States: switch -> pending -> confirmed (contact allowed). Fallback(connection_failed, local) -> offer open -> declined
(0 requests) | accepted (one request, then decision_needed).
