# Contract: the stored answer of a Claude API request of the AI verbs

## Files

See data-model.md. One file per text that came back; never replaced; `.used` once applied or kept.

## Texts the person sees (reader's wording, judge-5231-spec.md; for the owner's list)

- Answer area, stored (existing text, unchanged): "The full reply is saved in <file>."
- Panel status when an answer comes back: "An earlier answer from the Claude API (<call id>) that you didn't use is back.
  Nothing was sent."
- Status line with more than one: "<n> earlier answers from the Claude API weren't used. The newest is shown; all of them are
  in <folder>."
- Status line, one answer: "An earlier answer from the Claude API (<call id>) wasn't used; it is in <file>. Nothing was sent."
- Status line, songs without a workspace: "<n> earlier answers from the Claude API of songs without a workspace weren't used;
  they are in <folder>. They aren't shown, because those songs share one record. Nothing was sent."
- Status line for a file that can't be read: "An answer of an earlier Claude API request can't be read (<file>: <reason>).
  Nothing was sent."
- Refusal before a send (code `route.api.answer_folder_unwritable`): "the folder for this song's answers (<folder>) can't be
  made or written, so an answer couldn't be kept; nothing was sent"
- Answer area, not stored: the existing text stays for now (shared with the Claude Code route). Reader's proposal for the owner,
  for a write that failed after the answer came: "This answer couldn't be saved and is only in this window. If the program stops
  or the power fails, it is lost. Save it as a file to keep it."

## Proposed guide sentence (waits for the owner's yes; not in the guide before it)

In docs/guides/privacy-security.md, replacing "An answer that was not used is only in the window. You can show and copy it.
When the window closes or the program stops, it is lost. The studio asks before an answer is lost, except when the program
crashes or the power fails.":

> **An answer from the Claude API** is saved as plain text (not encrypted) before it is shown, in
> `claude-api/projects/<song>/replies/` in your application data folder, outside the song. It holds only the answer.
> It stays until you delete it (Delete in the answer area, or deleting the song's AI exchanges, which deletes used and
> unused answers); it is in no song archive and no song backup. When you open the song again, the newest answer you
> didn't use is shown and the others are named. If that folder can't be written, nothing is sent. If saving fails after
> the answer came (a full disk), the answer is only in the window and the studio asks before it is lost, except when the
> program crashes or the power fails.

(Reader's wording, judge-5231-spec.md. Songs without a workspace share one record: their answers are named, not shown.)

## Order of a send (adds step 5a to MG-4776's order)

5. Call the provider; no lock is held.
5a. Store the text that came back (this contract). A failure changes nothing else.
5b. Append the `answer` line (data-model.md); a failure changes nothing else.
6. Settle the reservation; write the closing line (unchanged).
