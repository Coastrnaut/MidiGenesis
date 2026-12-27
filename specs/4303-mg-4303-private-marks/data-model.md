# Data model: Real private marks (MG-4303)

## Private mark

| Field | Values | Rule |
|---|---|---|
| `id` | `pm1`, `pm2`, ... | Unique in the song. Never used again while any version of the song holds it. |
| `kind` | `song`, `track`, `section`, `bars` | Another value makes the list unreadable. |
| `tracks` | track numbers, ascending | `track`: one or more. `bars`: empty means all tracks. `song`, `section`: empty. |
| `start`, `end` | ticks, start before end | `section`, `bars` only. A section is stored as its range at the time of marking and follows the music like any range. |
| `by` | `person` or `program` | A person sets marks. The program sets one only to protect more (lost place, copies of marked music). |
| `at` | UTC time | For the list shown to the person. |
| `lost` | mark numbers | Only on a mark of kind `song` that the program set because places were lost (state `unsettled`). `by` is then `program`. |

At most 256 marks. No name, no reason and no other free text: a mark must not hold private words itself.

## Mark state of a song

| State | When | Effect on AI features |
|---|---|---|
| `none` | document version 1, no key | as today |
| `some` | readable list without `song` | as in the table of routes |
| `whole` | a mark of kind `song`, or marks that cover every note | every route that uses the song refuses |
| `unreadable` | the list can't be read, unknown kind, too many marks; version 2 without a list; a list in a version 1 document | as `whole`, with another message |
| `unsettled` | a rebuilt song lost the place of a mark (FR-015) | as `whole`, until the person settles it |

`unsettled` is stored as a mark of kind `song` with `"lost": ["pm3"]`, so that it survives saving. The person settles it by placing or removing the named marks.

Changes of state: `none` to `some` or `whole` by the person's act. `some` to `unsettled` by a rebuild. Back to `none` only by the person removing the last mark.

## Mark fingerprint

SHA-256 of the canonical list that applies to a version (its own marks joined with those of all branch heads), or the word `none`. Kept beside stored critiques, summaries,
candidates, saved requests and send records. It stays on this computer.

## Statement of content (part of a request, never sent)

| Field | Values |
|---|---|
| `content` | `no_song`, `full_song`, `cleaned_song`; no value means refuse |
| `present` | the way to read the present marks of the song the text was made from; none means refuse |
| `marks` | mark fingerprint under which the text was made |
| `left_out` | stage 2: number of tracks and ranges left out, for the local record |

Rules: `no_song` passes. `full_song` passes only if the present state is `none` and `marks` is `none`. `cleaned_song` (stage 2) passes only if the state is `none` or `some` and `marks` equals the
present fingerprint. Everything else is refused.

## Removed marks (workspace only)

The numbers of marks that the person has removed, kept as an event of the workspace. Used for one thing: a draft of a role or assistant that still holds
such a mark doesn't count for it, and doesn't bring it back when it is taken over. A version of the person that holds the mark (after undo or restore)
always counts.

## Cleaned copy (stage 2, memory only)

Song without marked parts (research D10), plus a local list for the person: track names and bars left out, number of chord symbols, sections and motifs left out, and the table that
translates new track numbers and names back. The list is never part of a request or an MCP answer.
