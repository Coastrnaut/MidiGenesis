# Data Model: MG-1317 (part 1 of 2)

All in memory; nothing is stored.

## NetworkModeChange (mg_qt, text only)
- before, after: `qt::NetworkMode` (Offline, LocalOnly, ApprovedRemote); labels "Offline", "This computer only",
  "Approved remote hosts".
- hosts: allowlist hosts of `after`, listed only when `after` is ApprovedRemote.
- Rule: no text when before == after.

## ProviderProfilesState (mg_qt)
- `Absent` (no `providerProfiles/version` and no `providerProfiles/json`), `Readable`, `Damaged` (json does not parse),
  `UnknownVersion` (version present and not 1), `Invalid` (parses, registry refuses it).
- Reset alert only for Damaged, UnknownVersion, Invalid; once per studio session; never writes.

## RequestShare (mg_core ai)
- `notes` (int64, note_events count of scoped contexts), `fields` (sorted set of field names other than note_events,
  e.g. tempo, metre, key, title, chords, sections, locks, constraints, song_sections, track_summaries, withheld),
  `toolArguments` (int, tool calls + tool results), `freeTextOnly` (no field, no notes, no tool argument).
- Never holds values or text.

## DestinationKey (mg_core ai)
- `provider` ("Claude API" | "Local server" | "Claude Code"), `host` (lower-case host name; "this computer" for Claude
  Code), `mock` (bool). Equality on all three.

## DestinationRow (mg_core ai)
- key, `requests`, `requestsWithNotes`, `notes`, `fields` (union), `toolArguments`, `freeTextRequests`.
- Order: first use in this studio window's run (the factory belongs to the window; spec Edge Cases, AC-3 scope).
- Text line: "<provider> at <host>[ (mock, not a real model)]: <n> request(s); notes in <k> (<notes> note events);
  song details: <fields or none>; tool arguments: <t>; free text only: <f>". Empty list: "Nothing was sent this session."

## OfflineRoles (mg_core orchestration)
- `roles` (distinct role names in roleOutcomes), `offline` (those whose last outcome has source "offline").
- Text: offline session -> "All roles ran offline (offline session)."; offline == 0 -> "No role ran offline.";
  else "<offline> of <roles> roles ran offline."
