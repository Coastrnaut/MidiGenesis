# Data model: MG-481 Visualization integration (test entities only)

| Entity | Fields | Source |
|---|---|---|
| History fingerprint | ordered lines "subject \| kind \| payload" for the session id, every task id and the workspace id (role configurations) | events table |
| Durable task map | plan key -> (state, provider profile) | MG-359 session view |
| View mapping | per view: plan key -> (state, provider) or the record ids it shows | each read model / panel |
| Divergence note | feature ids of views not merged at integration time | evidence README |

Restart delta allowed: exactly the MG-357 restart transitions (actor system) and the session status record.
