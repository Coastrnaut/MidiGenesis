# Contract: Live batch route

## Requests

All go through the guarded transport with the headers of a normal Claude request. `{base}` is the configured Claude address.

| Action | Request | Answer limit |
|---|---|---|
| send | `POST {base}/v1/messages/batches`, body `{"requests":[{"custom_id":NAME,"params":BODY}]}` | 64 KiB |
| status | `GET {base}/v1/messages/batches/{id}` | 64 KiB |
| results | `GET {base}/v1/messages/batches/{id}/results`, only after `ended` and a results address with the same scheme, host and port and no user name part | 32 MiB, 100 lines |
| stop | `POST {base}/v1/messages/batches/{id}/cancel`, body `{}` | 64 KiB |

Before each one, in this order: network mode and address, consent, key. A send also checks before consent that every request
names the configured model, and directly before connecting the payload approval, when one is set. Nothing is retried.

## Offer text

After the amounts of MG-1330: how long the provider keeps the batch, that this program does not delete it there, then
`Source: ADDRESS, checked DATE.`

## Provider window

| Control | Behaviour |
|---|---|
| `studioBatchOffer` | shows the offer for the connection check or the reason there is none; contacts nothing |
| `studioBatchSend` | on only while an accepted-able offer is on screen; pressing it is the acceptance and sends once |
| `studioBatchCollect` | on only while a batch is open; asks once for its results |
| `studioBatchNote` | the offer, the state of the batch, the result or the reason |

A setting change withdraws the offer. Without a place for the batch record, the send is refused and nothing leaves.
