# Contract: the stored answer of a Claude API request of the AI verbs

## Files

See data-model.md. One file per text that came back; never replaced; `.used` once applied or kept.

## Texts the person sees (lead wording for the owner's list)

- Answer area, stored (existing text, unchanged): "The full reply is saved in <file>." and, for an answer not used, "The full
  reply is saved in <file>. You can show or copy it below."
- Answer area, not stored (existing text, unchanged): "This answer is only in this window. If the window closes, the program
  stops or the power fails, it is lost. Save it as a file to keep it."
- Panel status when an answer comes back at opening (new): "An answer of an earlier Claude API request (<call id>) that wasn't
  used is back. Nothing was sent."
- Status line with more than one (new): "<n> answers of earlier Claude API requests weren't used; they are in <folder>."
- Refusal before a send (new, code `route.api.answer_folder_unwritable`): "the folder for this song's answers (<folder>) can't be
  made or written, so an answer couldn't be kept; nothing was sent"
- Status line for a file that can't be read (new): "An answer of an earlier Claude API request can't be read (<file>: <reason>)."

## Proposed guide sentence (waits for the owner's yes; not in the guide before it)

In docs/guides/privacy-security.md, replacing "An answer that was not used is only in the window. You can show and copy it.
When the window closes or the program stops, it is lost. The studio asks before an answer is lost, except when the program
crashes or the power fails.":

> **An answer from the Claude API** is saved as plain text, exactly as it came, before it is shown, in
> `claude-api/projects/<song>/replies/` in your application data folder, outside the song. It holds only the answer, not your
> request. It stays, also after you used it, until you delete it: Delete in the answer area, deleting the song's AI exchanges,
> or by hand. It is in no song archive or song backup. An answer you didn't use comes back the next time you open the song.
> When that folder can't be written, nothing is sent; if the file can't be written after the answer came, the answer is only in
> the window and the studio asks before it is lost, except when the program crashes or the power fails.

## Order of a send (adds step 5a to MG-4776's order)

5. Call the provider; no lock is held.
5a. Store the text that came back (this contract). A failure changes nothing else.
5b. Append the `answer` line (data-model.md); a failure changes nothing else.
6. Settle the reservation; write the closing line (unchanged).
