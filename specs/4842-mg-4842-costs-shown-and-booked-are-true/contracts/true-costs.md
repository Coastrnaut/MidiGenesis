# Contract: true costs (MG-4842)

## What the AI verbs book for a failed answer

The first row that fits counts. Since MG-5240 (on main before this feature) the shared cost rule decides the second and the fourth row: an error inside an answer has no
error status, so its amount stays set aside. `answerStarted` was therefore not taken over.

| Answer | Booked |
|---|---|
| cancelled by the person or a setting | the amount set aside, as today |
| failed after it had begun (`answerStarted`), any kind | the amount set aside |
| declined, use reported and price known | its cost |
| refused before any answer | as today: 0 for a rate limit, billing, sign-in, permission, not found or invalid request |
| anything else | the amount set aside, as today |

A billing error stops the AI verbs in both the second and the fourth row, with the outcome `spend_refused`.

## The price of one use

1. The price of the served name.
2. Otherwise the price of the chosen name, when the served name is the chosen name, or that name followed by `-` and eight digits that form a date (YYYYMMDD).
3. Otherwise unknown. The song's record keeps the amount set aside; the audit says unknown.

A request to `claude-haiku-5-5` or a dated version of it with more than 100,000 prompt tokens (input, cache writes and cache reads together) has an unknown cost at step 1 and 2:
"Claude Haiku 5.5 costs more above 100,000 prompt tokens, and only one price is stored". Before a send this is `budget.price_missing`, with the text in Wording 4.

`priced_as` in the audit export: the chosen name, only in a line whose cost was worked out by step 2 under another served name.

## Wording (new; for the owner)

The plan step, after the sentence about layers and the answer limit:

1. Price known: "Set aside for one request: 0.207640 USD (estimated input and the longest possible answer). One repair request may follow."
2. No complete price, paid model: "There is no price for {model} yet, so the cost is unknown. One repair request may follow."
3. Another reason: "The cost of one request is unknown: {reason}. One repair request may follow."

A model on this computer without a price: only "One repair request may follow."

Before a send:

4. "the cost of this request is unknown ({reason}); nothing was sent. Make the request shorter, or allow sending without a price in the Provider studio (Cost and budget)"

The AI verbs over the Claude API, for the same reason (`route.api.unpriced`):

5. **Waits for the owner, not built** (until then the existing text stands: "the model {model} has no complete price, so the worst case cannot be reserved; nothing was sent"):
   "the cost of this request is unknown ({reason}; this request is estimated at 100001 tokens); nothing was sent. Make the request shorter, or choose another model"

The question about the Claude API: unchanged, with the currency of the price in place of "USD".
