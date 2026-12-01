# Data model: MG-438 Track management

| Entity | Fields | Rules |
|--------|--------|-------|
| `Track` (existing) | + `group` (string, optional) | 0..64 bytes, no control characters; serialized as `"group"` only when non-empty |
| `NewTrack` | `name`, `role`, `program` | name rules as rename; program 0..127 |
| `AddedTrack` | `id`, `channel`, `notice` | id = `allocateId()` (strictly greater than every id issued, persisted `nextId`) |
| `RemovalConfirmation` | `track`, `fingerprint`, `name`, `notes`, `controls` | valid only for that track and while `songFingerprint(song) == fingerprint` |

Name rules: trimmed of spaces and tabs; 1..64 bytes; no characters below 0x20.

Errors: `track.unknown`, `track.bad_name`, `track.no_change`, `track.locked`, `track.bad_program`,
`track.bad_group`, `track.confirmation_required`, `track.stale_confirmation`, plus pass-through
`pianoroll.color_malformed`, `pianoroll.color_low_contrast`, `pianoroll.unknown_track`.

Channel choice for a new track: Drums/Percussion use channel index 9. Other tracks get the lowest index in 0..15
other than 9 that no track uses. If every index is used, they get the lowest least-used index, with the notice
"channel N is shared".
