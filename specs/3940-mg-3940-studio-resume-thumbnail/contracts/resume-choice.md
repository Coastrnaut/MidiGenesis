# Contract: resume choice (studio)

Shown by the session controls bar's Resume when the bar has an items source.

| Element | Content |
|---|---|
| Title | `Resume this run?` |
| Count line | since MG-4951: `N item(s) are not finished. To continue from the saved records: C.`, with the waiting and uncertain items counted apart (specs/4951-mg-4951-resume-count-uncertain/contracts/count-line.md) |
| Thumbnail | one per item, size by class: compact 96x54, regular 160x90, wide 240x135; accessible name `<name>: <state>` |
| Size line | `Thumbnails sized for a <compact|regular|wide> screen (available <W> x <H> px)`, or `(available size not known)` |
| Legend | one row per mark drawn: `<short text> - <meaning>` |
| Buttons | `Resume` and `Not now` (default) |

Marks: NotStarted `not started` - "has not run yet"; WaitingApproval `waiting for approval` - "waits for your approval";
Interrupted `interrupted` - "stopped before it finished; it runs again from its saved records";
Uncertain `uncertain` - "its answer may be lost; it is never sent again without your decision".

Bar status texts: no items `Nothing to resume.`; the saved session can't be read (no choice opens)
`Nothing was resumed: the saved session could not be read: <reason>`; Not now `Nothing was resumed.`; Resume: the existing
`Resumed from the saved records.` or the existing refusal text.
