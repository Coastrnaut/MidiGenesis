# Contract: Record of the run

`checkpointKeepingDraft(branch, reason, caller, session)`

| Case | Result |
|---|---|
| the branch has a record with a text, newest or older | the new record names the text of the newest one that has one |
| no record of the branch has a text | the new record has none |
| the text is damaged | the record is written all the same and names it again; the damaged record and its bytes stay byte for byte; the reader passes it over (next table) |
| read-only song, or the caller is an agent | the errors of `checkpoint` (`ws.service.read_only`, `ws.service.not_permitted`) |
| unknown branch | the error of `checkpoint` |

`storedDrafts(branch)`, and `latestDrafts(branch)`, which gives only its text

| Case | Result |
|---|---|
| records without a text, newer than one with a text | passed over |
| an emptied text | is the text; nothing older is looked at |
| a set without any text, or only with the window's view | since MG-5220: passed over like a record without a text (`specs/5220-mg-5220-stage-save-points-keep-drafts/contracts/restored-texts.md`) |
| a text that is missing, damaged or of another kind | passed over and listed as unreadable; the record stays |
| only unreadable texts, or none | an empty text, and the list |
| another read error of the song file | that error |
| a caller that writes a new text made from the one it reads, while a newer text is damaged | it asks `draftsToExtend`, which gives the error; `saveDraft`, the New Song steps and `studio song` do so |
| the same text in several records in a row | the newest one, and the first one of the row (when and by whom it was stored first) |

Texts of Run controls when the window could not store the typed text at the press:

- added to the message of Pause and of "Save and close": "What you typed is not kept yet (<reason>). The studio tries again every <n> seconds."

It is added after the message of the action and never replaces it. The same holds while the composer works (MG-4749): the text is stored after the run is held, and before the pause is recorded.
