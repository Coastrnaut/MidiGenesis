# Data model: MG-872
Keys list result (`keys list`, `ai::keyRingView`): `keys[]` = {label, active, cap_usd, spent_usd, reserved_usd,
remaining_usd, exhausted, removed, credential_present}; `active`; `combined_cap_usd`; `combined_spent_usd`;
`combined_reserved_usd`; `combined_remaining_usd`; `rollovers[]` = MG-871 records {at, from, to, reason, spent_micros}.
No field holds key text.
