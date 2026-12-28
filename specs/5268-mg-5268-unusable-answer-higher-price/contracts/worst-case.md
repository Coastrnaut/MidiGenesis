# Contract: the worst case of an answer without a full usage

`worstCaseOfAnswer(held, counts, prices, asked, served)`

- `held`: the tokens and the cost that were reserved, at the prices of `asked`.
- `counts`: what could be read of the usage; 0 means "no usable count".
- `served`: the name that the answer gave; empty when it gave none.

It is asked only when the answer gave no full usage, the request was sent, and it isn't on the closed list of errors that cost nothing.

| The model that answered | Amount | `model` | Mark |
|---|---|---|---|
| none named, or the asked one (also with a date) | worst case at the asked price | asked | none |
| another, its worst case costs no more | worst case at the asked price | asked | none |
| another, its worst case costs more | worst case at its price | the other | `higher` |
| another, without a complete known price | worst case at the asked price | asked | `priceUnknown` |
| another with a known price, and `held` has no known cost | worst case at its price, input at the dearer of the plain and the storing price | the other | `higher` |
| any without a known price, and `held` has no known cost | unknown, as before | asked | none |

"Worst case" always means: the held tokens, with each usable count above its part in that part's place (MG-5240).

What always holds:

1. The amount is never below `held`.
2. The tokens don't depend on the price.
3. Without a second model the result is exactly that of MG-5240.

What each limit does with it:

| Limit | When the amount is above the reservation | Reason beside the amount |
|---|---|---|
| Session | counts the amount; the request's own cost record books the same | yes |
| Song project | writes the amount as the attempt's use | none is kept |
| Single AI action | books the amount in place of the reservation | none is kept |
| Batch | counts the amount for this request of the batch | yes |

For `priceUnknown` the request's own cost record books the reservation (or more, with a usable count above its part) and gives no billed amount.

Words of the reason:

- no other model: `usage not reported; worst case counted; <as before>` ("counted" takes the place of "charged" in MG-5240's contract, its last table)
- higher: `usage not reported; worst case counted; <as before>; another model answered, the higher price is booked`
- price unknown: `usage not reported; worst case counted; cost unknown: no price for <model>, which answered; <as before>`
