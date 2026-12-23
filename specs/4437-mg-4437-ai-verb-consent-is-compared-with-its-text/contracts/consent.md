# Contract: what a stored consent covers

| Consent | Counts while | Otherwise |
|---|---|---|
| AI verbs, Claude API, per song | model, key label, cost limit and text are the same | the question appears with today's text; the check inside the send refuses with `route.api.consent_required` |
| Provider | provider, address and model are the same and its number is not below the number of the text | the question appears |

Raising the number of a provider text:

1. change the text;
2. raise `kConsentTextVersion` (Claude API, approved remote server, Connect Claude) or `kLocalConsentTextVersion` (server on this computer);
3. put the new text with its new number into the table of `test_consent_dialog`.

A change of a consent text is the owner's decision.
