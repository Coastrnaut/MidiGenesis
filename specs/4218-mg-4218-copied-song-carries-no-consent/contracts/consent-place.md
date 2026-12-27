# Contract: consent place (MG-4218)

## `studio consent show` (consents[] entries)

| Field | Value |
|-------|-------|
| recorded | true only for a consent recorded for this song at this place |
| note | absent, `moved` or `copy` (only when a consent for this song exists at another place) |
| note_text | the note sentence below; absent without a `note` |

Beside `consents[]`, only when the file system gives no creation time for the song's database file:

| Field | Value |
|-------|-------|
| place_file | `unknown` |
| place_file_text | "file unknown: this file system gives no creation time, so the song is recognised by its folder and file number only" |

## Provider calls

No consent at this place: `studio.consent.required` (exit 8), message `no consent is recorded for scope '<scope>'
...`, followed by the note sentence when there is one. Nothing is sent or reserved.

## Note sentences

- `moved`: "this song was moved since the consent was given; consent again here"
- `copy`: "this song is a copy, a restored backup or an unpacked archive of the song you consented for; consent again here"

## Place cannot be read

A `--project` folder whose database file cannot be looked up (any file system error other than "not there") or identified:
`studio.consent.place` (exit 8), no consent; nothing is sent, reserved or written. In the store and the studio window the
same error is `ws.consent.place`.

## No folder given

The studio window's check of a song in a folder, called without the folder or with a folder that holds no song database:
`ws.consent.place_required`, no consent. A song held in memory has its own check.

## Store

Song grants may carry `place` and `file` (64 hex characters each). No path text is ever stored.
