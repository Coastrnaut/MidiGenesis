# Contract: message and button for a reply that was not used

## Message

Added after the reason, with one blank between:

- saved: `The reply is saved in <path>.`
- saved without private parts: `The reply is saved in <path>, with private parts removed.`
- no file: `The reply could not be saved.`

The path is written as the system writes it. Nothing is added when no reply arrived, or when it was used.

## Result text

When one press brought more than one reply, one line for each: `Reply <n>: ` and the sentence above.

## Button

- Object name `proofEReplyFolder`, text `Open the folder of the saved reply`, spoken name the same; hidden when no reply of the send has a file.
- Reached with Tab after the result buttons; Space presses it.
- Shown until the next send starts.
- Effect: the folder of the last reply that has a file opens. When it is gone or the system refuses: `The folder <path> could not be opened.`
