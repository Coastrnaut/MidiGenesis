# Contract: what a stored consent covers

| Consent | Counts while | Otherwise |
|---|---|---|
| AI verbs, Claude API, per song | model, key label, cost limit and text are the same | the question appears with today's text; the check inside the send refuses with `route.api.consent_required` |
| Provider | provider, address and model are the same and its number is not below the number of the text | the question appears |

Raising the number of a provider text:

1. change the text;
2. raise `kConsentTextVersion` (Claude API, approved remote server, Connect Claude), `kLocalConsentTextVersion` (server on this computer) or
   `kLanConsentTextVersion` (server on the local network) to a number that no text has had;
3. put the new text with its new number into the table of `test_consent_dialog`.

A change of a consent text is the owner's decision.

Numbers since MG-2528, whose texts also name the parts of a request and the tools: Claude API, approved remote server and Connect Claude 4,
server on this computer 5, server on the local network 3 (MG-2334). Everybody with an older yes is asked once more; FR-008 and FR-009 hold
for MG-4437 itself. A yes for one of them never counts for another, because the provider or the address differs.
