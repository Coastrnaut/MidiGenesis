# Data Model: MG-4260

## Checked reply (extended)

| Field | Meaning |
|---|---|
| `diagnostics` | findings that refuse the answer (as before, now only errors, a stop of the reader, or a missing end) |
| `warnings` | the other findings, warnings first and then notes, both in chart order, each as the reader's text with its line |

`canApply()`: there is a result and no diagnostics. Warnings don't count.

## Answer (in the panel's answer box; memory only)

| Field | Meaning |
|---|---|
| text | the bytes as they came |
| call id | for the suggested file name |
| music | the answer is for a song or an edit, or holds chart lines |
| paid | the transport isn't a stand-in |
| route file | the file that the route wrote and that holds the whole answer, or none |
| not used | refused, not storable, or not applied after all (MG-3939); Show, Copy and Delete are offered |
| kept in the song | the edit is a kept candidate |
| applied, saved | set by Apply and by Save |
| copy note | whether the song's transcripts hold this call: nothing said when they are off, kept, or not kept |
| private parts | how many e-mail addresses, file paths and keys were found; shown, never removed |

### May the answer be dropped?

1. No answer, applied, or a file (saved, or the route's) that still exists: yes, without a question.
2. The person leaves (closes) and the edit is kept in the song: yes, without a question.
3. Not a paid song or edit: yes without a question on Cancel; on Send and on closing only if it doesn't count as "not used".
4. Otherwise ask. Save: yes if the file was written. Discard: yes. Go back, Escape, or a failed save: no.

### Changes of state

- answer arrives: all flags are set anew.
- edit kept as candidate: kept in the song.
- Apply succeeds: applied. Apply is refused: not kept in the song any more, text opened.
- new-song window can't store the applied song: applied is taken back, text opened.
- Save writes the file: saved. A failed save changes nothing.
- Cancel, or a Prepare that drops a usable result, after the rule above said yes: the box is emptied.
- Prepare after a refusal: the box stays. Send asks; the next answer that arrives takes the place of the old one.
- another kind of request or selection closes the preview: a paid answer stays as "not used", any other goes.
- Delete, after its question: the box is emptied and the route's file removed; if that fails, both stay.
