# Data model: MG-3044

BatchRow::leadState: "" (no lead value; lookup not asked) | "mapped" | "no_match" | "invalid" | "not_looked_up" (io or parse failure; set only when a lead value was given). Scored rows have "" or "mapped"; failed lead rows "no_match" or "invalid".
LeadLookup: {state ("mapped" | "no_match" | "invalid"), track (nullptr unless mapped)}; `leadLookup(song, value, why)`: a `#N` value -> mapped or invalid (melodyTrackByIndex); a name with no track of exactly that name -> no_match (why = today's melodyTrackByName message, unchanged); otherwise melodyTrackByName -> mapped or invalid with its why.
Status of a failed lead row: "error: melody-track: " + state + ": " + why.
Summary `lead_states` (only with --lead-lane-from): {mapped, missing (ok rows with leadState ""), no_match, invalid, not_looked_up}; the five add up to `rows`.
