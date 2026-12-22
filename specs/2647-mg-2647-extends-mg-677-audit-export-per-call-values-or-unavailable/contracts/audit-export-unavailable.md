# Contract: per-call values or unavailability (MG-2647 part 1)

Call line (in addition to MG-677 and MG-2646): `"app_version": "0.1.0" | "unknown"`,
`"capability_fingerprint": "mg.capfp/1:<hex>" | "none" | "unknown"`, `"selection": "pinned"`, `"pin_held": false`,
`"unavailable": ["millis", "usd", "tokens", "stop_reason_raw", "effort_sent"]`.

Every exported field of a call is either a value or named in `unavailable`.
