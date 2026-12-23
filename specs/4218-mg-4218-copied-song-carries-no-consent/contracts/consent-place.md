# Contract: consent place (MG-4218)

## `studio consent show` (consents[] entries)

| Field | Value |
|-------|-------|
| recorded | true only for a consent recorded for this song at this place |
| note | absent, `moved` or `copy` (only when a consent for this song exists at another place) |

## Provider calls

No consent at this place: `studio.consent.required` (exit 8), message `no consent is recorded for scope '<scope>'
...`, followed by the note sentence when there is one. Nothing is sent or reserved.

## Note sentences

- `moved`: "this song was moved since the consent was given; consent again here"
- `copy`: "this song is a copy, a restored backup or an unpacked archive of the song you consented for; consent again here"

## Store

Song grants may carry `place` and `file` (64 hex characters each). No path text is ever stored.
