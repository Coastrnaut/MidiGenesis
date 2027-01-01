# Research: MG-4932

Code read on b934bf3c77.

- **Where the text is lost.** `QuickStartWizard::keepDraft` writes `quickStartToText(draft())` on Next, Back, Cancel and close, whatever
  the lengths. `loadKeptDraft` uses `parseQuickStart`, which refuses the whole draft with `composer.quickstart.limit` (title over
  128 bytes, folder over 1024) or `composer.brief.limit` (`textField` and `listField` in brief.cpp). The form starts empty and the next
  `keepDraft` replaces the stored text.
- **Decision: a second reader, not a looser first one.** Rationale: `parseBrief` also guards the stored brief of a song, brief files,
  history and the command line, and `parseQuickStart` has tests for its refusals. Alternatives: raise the limits (the song's
  brief limit is a contract of MG-447); cut the text to the limit (loses its end); keep the raw text in a second setting (two
  copies of one draft).
- **Decision: one body for both readers.** Rationale: two copies of the field list would drift when a field is added.
- **Decision: an error list, not a flag in the draft.** Rationale: `QuickStartDraft` is compared and written; a flag would change both.
- **Characters and bytes.** `QLineEdit::setMaxLength(128)` counts UTF-16 units. A title or mood of 128 Japanese characters is 384
  bytes, so it can be typed and was refused when read. A title of more than 128 units can't be typed.
- **Next still refuses.** `QuickStartFlow::next` checks the title and calls `validateBrief`, which reports "The description is longer
  than 16 KiB."; `checkLocation` checks the folder.
- **Found beside it.** A damaged or newer draft was also replaced by just opening and closing the wizard (user story 3).
