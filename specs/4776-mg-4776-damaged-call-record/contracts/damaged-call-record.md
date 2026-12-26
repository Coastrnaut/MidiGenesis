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

A new send, code `route.api.record_unreadable` (shown today; `another song` for another song's record, the code in brackets says why):

> the record of Claude API requests of this song can't be read (io.not_found), so earlier requests can't be checked; nothing was sent

## Order of a send

1. Consent, limits and, for a resend, the first resend check.
2. Take the cost limit lock; choose the number; write the reservation.
3. For a resend: write the resend line; the check runs again under the record's lock. Refused: the reservation is settled as not sent.
4. Write the open line; let the cost limit lock go.
5. Call the provider; no lock is held.
6. Write the closing line.
