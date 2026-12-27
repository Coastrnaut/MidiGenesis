# Data model: MG-4071

- **Network key** (text): `mode,a:<host>:<port>...,l:<host>:<port>...` in stored order; part of the route key of the compose
  and verb chains; recorded with the API verb route session (`verbApiNetKey_`) and as the last seen key (`netKey_`).
- **Route key**: kind | model endpoint | entry | output limit | spend-safety key | network key.
- State: kept provider -> (network key differs) -> cancelled and dropped -> rebuilt on the next route with the stored settings.
