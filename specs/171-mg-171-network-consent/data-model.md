# Data Model: MG-171 Network consent

| Entity | Fields | Rules |
|---|---|---|
| ConsentRequest | providerName, destination (scheme://host:port), dataCategories, model, maxOutputTokensPerRequest, maxRequestsPerSession (0 = none), costNote | key = providerName + "|" + destination + "|" + model |
| ConsentScope | None, Session, Persistent | None unless the user chose Allow |
| ConsentStore | session map (memory), persistent grants (settings `consent/<sha256 prefix>` = key), listeners | revoke removes both and notifies; revokeAll clears all |
| ConsentGatedProvider | inner provider, store, request, revoked flag, sent counter | gate only when inner.capabilities().requiresConsent |
| ProviderWorkQueue | FIFO of (request, completion) | each item re-checks consent before starting |

State: Ungranted -> (Allow session) Session | (Allow always) Persistent -> (revoke) Ungranted; a gated
provider that observed a revocation stays Revoked for its lifetime.
