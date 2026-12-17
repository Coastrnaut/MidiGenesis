# Data model: MG-3647

## Count row
`lane` (lane code), `section` (int), `field` (pitch, onset, duration, velocity, added, removed, replace, other),
`requested`, `applicable`, `changed`, `scored`, `accepted` (ints). Invariant for tested records:
`scored <= changed`, `accepted <= scored`.

## Request record
`id`, `outcome` (tested, no-op, refused, empty-scope, unsupported, failed, pending), `reason` (string, required unless
tested), `lanes` (requested lane codes), `counts` (count rows, sorted by lane, section, field), `lead_changed` (bool),
`lead_event_ids` (sorted ids of changed and removed lead events), `lead_added` (int), `lead_sections` (sections where
the lead changed).

Rules: only `tested` records add to changed, scored and accepted totals, tested lanes and the lead test. A scored row
with no changed event is `no-op`; a row without scores is `refused` unless the caller names another outcome.

## Expected lane
`lane`, `track`, `section`, `notes` (editable), `locked` (locked notes), `eligible` (`notes > 0`); or `unknown` with the
error text. Tracks with notes only outside the touched sections are listed under `other_lanes` by track name.

## Coverage receipt (`mg.coverage.receipt/1`)
`parent_sha256`, `lead`, `arm` (single-lane, all-part), `sections`, `expected`, `other_lanes`, `tested_lanes`,
`changed_lanes`, `accounting` (lane → tested | untested: reason | missing | unknown), `untested` (id, outcome, reason),
`totals` (count rows summed over tested records), `requests` (count of records by outcome), `records`, `status`
(COMPLETE, INCOMPLETE), `lead_tested`, `summary`, `sha256` (fingerprint of the receipt without `sha256`).

State: a receipt is INCOMPLETE while any request is pending or failed, any expected lane is unknown, or (single-lane)
any eligible lane is missing.
