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
| paid | the transport isn't a stand-in |
| route file | the file that the route wrote and that holds the whole answer, or none |
| not used | refused, not storable, or not applied after all (MG-3939); Show, Copy and Delete are offered |
| kept in the song | the edit is a kept candidate |
| applied, saved | set by Apply and by Save; in the brief part "applied" also means that the draft line or the song's record holds what came of the answer |
| song in memory | the new-song window: "applied" and "kept in the song" don't make the answer safe until the song has a folder |
| draft line | the line of the open song that holds the song of this answer (brief part), or none |
| copy note | whether the song's transcripts hold this call: nothing said when they are off, kept, or not kept |
| private parts | how many e-mail addresses, file paths and keys were found; shown, never removed |

### May the answer be dropped?

1. No answer, or a file (saved, or the route's) that holds all of it now: yes, without a question.
2. The song isn't only in memory, and the answer was applied, or the person closes and the edit is kept in the song: yes, without a question.
3. A stand-in's answer: yes without a question on Cancel; on Send and on closing only if it doesn't count as "not used".
4. Otherwise ask. Save: yes if the file was written. Discard: yes. Go back, Escape, or a failed save: no.

### Changes of state

- answer arrives: all flags are set anew.
- edit kept as candidate: kept in the song.
- Apply succeeds: applied. Apply is refused: not kept in the song any more, text opened.
- new-song window can't store the applied song: applied is taken back, text opened.
- Save writes the file: saved. A failed save changes nothing.
- Cancel, or a Prepare that drops a usable result, after the rule above said yes: the box is emptied.
- Prepare after a refusal: the box stays. Send asks; the next answer that arrives takes the place of the old one.
- another kind of request or selection closes the preview: a paid answer, also one to a question, stays as "not used"; a stand-in's usable
  answer goes.
- brief part, a brief arrives: one box for it, hidden while a file holds it. It is "applied" when the record of a run in the song holds the
  brief. The next AI brief takes its place, after the rule above.
- brief part, a song arrives: one box for each answer. The first answer, and the repair that gave the song, carry the draft line. They are
  "applied" if the song can be applied, otherwise "not used".
- brief part, that song can't be applied any more (a stale Apply, a failed store, another run or an offline song in its place): "applied" is
  taken back, and without a file the answer is "not used" (FR-031).
- new-song window, a song was stored: the box of its answer is emptied; the boxes of other answers stay, and so does the window.

### May the window close?

1. A paid request runs: ask. Keep open: no. Stop: no for now; the window closes again by itself when the request has ended.
2. Then every answer in the window by the rule above, those of the brief part too.
- Delete, after its question: the box is emptied and the route's file removed; if that fails, both stay.
