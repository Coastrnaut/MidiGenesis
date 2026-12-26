# Contract: damaged lines in the record of requests

## Texts (new wording, for the owner)

One line:

> Line 4 of this song's record of Claude API requests is damaged. Requests may be missing here. Check your Claude account before you send anything again.

No number of requests is given: a line written behind a cut-off one is lost with it, so one damaged line can hide several requests.

Several lines (first five by number, then the number of the others):

> Lines 1, 2, 3, 4, 5 and 2 more of this song's record of Claude API requests are damaged. Requests may be missing here. Check your Claude account before you send anything again.

Lines of a newer version, after the damaged ones:

> Line 4 of this song's record of Claude API requests was written by a newer version of the studio. This version can't show it; open the song in the newer version to see the whole record.

> Lines 4 and 9 of this song's record of Claude API requests were written by a newer version of the studio. This version can't show them; open the song in the newer version to see the whole record.

Place: in MG-4716's notice where "Some lines could not be read." stood, before "The record of earlier Claude API requests can't be read."; and in the status line of a window that asks no questions, two spaces after what is there.

Refusals, code `route.api.resend_record_damaged` (no product door shows them today):

> line 2 of this song's record of Claude API requests is damaged, so call api-call-1 may have been answered or sent again already; check your Claude account; nothing was sent

Code `route.api.resend_record_newer`:

> line 2 of this song's record of Claude API requests was written by a newer version of the studio, so call api-call-1 may have been answered or sent again already; check your Claude account; nothing was sent

Code `route.api.resend_record_damaged` again:

> this song's record of Claude API requests can't be read, so call api-call-1 can't be checked; nothing was sent

Reader 5, the record of its costs (FR-004). Code `route.api.resend_record_damaged`:

> the record of this song's costs can't be read, so call api-call-1 can't be checked; nothing was sent

Code `route.api.resend_not_uncertain`, when the cost entry shows that the request ended:

> the record of this song's costs shows that call api-call-1 ended (answered, charged or not sent); check your Claude account; nothing was sent

A new send, code `route.api.record_unreadable` (shown today):

> the record of Claude API requests of this song ("SONG") can't be read (CODE), so earlier requests can't be checked; nothing was sent. The file is FILE. Close other programs that use it, or put it back from a backup, and try again. If it stays unreadable, look in your Claude account for requests of that song, then move the file to another folder and put an empty file with the same name in its place: the studio can send again, and it no longer lists that song's earlier requests.

For another song: `of the song "SONG"`, or `of another song (its name isn't recorded)` when no send was made for it since this feature.

A new send of a song whose record is missing, code `route.api.record_missing`; the same text stands in the notice and in the status line:

> This song's record of Claude API requests is missing, but the record of its costs shows earlier requests. No request for this song is sent through the Claude API from the AI verbs until you put the file back or make an empty one. The missing file is FILE. Put it back from a backup. If you have none, look in your Claude account for earlier requests, then make an empty file with this name: the studio can send again, and it no longer lists the earlier requests.

When the record of its costs is damaged or can't be read (MG-4716 RECHECK c 3, d 3):

> This song's record of Claude API requests is missing, and the record of its costs is damaged or can't be read, so earlier requests can't be checked. No request for this song is sent through the Claude API from the AI verbs until you put the file back or make an empty one. The missing file is FILE. Put it back from a backup. If you have none, look in your Claude account for earlier requests, then make an empty file with this name. The record of its costs is budget-journal.jsonl in the same folder; if it can't be read, put it back from a backup too. An older copy leaves out later costs; compare it with your Claude account. Once it can be read, the studio can send again, and it no longer lists the earlier requests.

When the record is there but empty (only blank space) and the record of its costs is damaged or can't be read (ruling 451, FR-016; lead wording for the owner's list):

> This song's record of Claude API requests is empty, and the record of its costs is damaged or can't be read, so earlier requests can't be checked. No request for this song is sent through the Claude API from the AI verbs until it can be read. The record of its costs is budget-journal.jsonl in the same folder as FILE. Put it back from a backup. An older copy leaves out later costs; compare it with your Claude account. Once it can be read, the studio can send again.

An empty record beside a cost record that can be read sends as before (US4 scenario 2).

Each send keeps the song's title in a new small file `song.json` beside its record (`{"schema":"mg.studio_api_song/1","title":"SONG"}`). It stays on this computer, goes with the records (FR-015), and is never written when it looks like an access key. The consent record doesn't change, and it still holds no title.

## Order of a send

1. The record isn't missing (FR-016); consent, limits and, for a resend, the first resend check.
2. Take the cost limit lock; choose the number; make the record when there is none; write the reservation.
3. For a resend: write the resend line; the check runs again under the record's lock. Refused: the reservation is settled as not sent.
4. Write the open line; let the cost limit lock go.
5. Call the provider; no lock is held.
6. Write the closing line.
