# Contract: route.api.retired (MG-4105)

| Field | Value |
|---|---|
| failureCode | `route.api.retired` |
| outcome | `refused` |
| providerCalled | false |
| failureText | "the AI settings changed after this Claude API route was made; nothing was sent; prepare the change again" |

A send running when the route is retired ends `cancelled` with `route.api.cancelled` (held as uncertain, never resent).
