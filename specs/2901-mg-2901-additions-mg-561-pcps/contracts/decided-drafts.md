# Contract: decided drafts

- The reader returns, for the whole song, the taken drafts and the approvals that name none. It returns an error when the versions can't be read; it never guesses.
- The correction of a session record changes only the status of rows whose status is staged or restaged, by the table in data-model.md.
- A row with status applied, withdrawn or unknown can't be approved or rejected; trying says "<id> is not awaiting approval." and stores nothing.
- When the reader fails, the session opens with its saved rows and its status line adds: " It could not be checked whether a waiting change is already in the song (<code>)."
- An unknown row shows, behind its summary: "It isn't known whether this change is in the song."
- `studio proposals list`, `accept` and `reject` use the corrected state. Accept and reject of a taken proposal give today's refusal for a decided proposal.
