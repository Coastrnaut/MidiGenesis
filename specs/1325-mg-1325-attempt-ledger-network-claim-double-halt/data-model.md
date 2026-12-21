# Data Model: MG-1325

- Attempt event (mg.evidence.attempt/1) adds, only when claimed and after `utc`: `network` = "observed_none" |
  "declared_none"; `capture_sha256` = 64 lowercase hex (only with observed_none).
- Egress capture (mg.evidence.egress_capture/1): `{"schema":..., "transport_attempts":int>=0, "network_objects":int>=0,
  "host_lookups":int>=0}`; observed none iff all three are 0.
- Double halt: a cell with a `spend_refusal` event at two different attempts (normally 1 and 2).
