# Contract: private marks in the song

## Stored form

`metadata["privacy.marks"]`, compact JSON, sorted by number, example:

```json
[{"at":"2026-12-23T11:00:00Z","by":"person","id":"pm1","kind":"track","tracks":[7]},
 {"at":"2026-12-23T11:01:00Z","by":"person","end":30720,"id":"pm2","kind":"bars","start":15360,"tracks":[3,4]}]
```

A song with this key has `"schemaVersion": 2`; without it `1`, and every byte is as before.

## Life of a mark

| Step | Rule |
|---|---|
| Save, open, autosave, recovery, backup, archive, song folder, song file | unchanged |
| Undo, redo, restore | join by number (research D3) |
| Set, remove | every branch whose newest version is the person's, in one step; a draft of a role or assistant keeps its version and follows through the present marks (research D5) |
| New branch, draft, candidate | keeps the marks of its base; the present marks of all branches protect it as well |
| A version, draft or candidate saved as a file or song of its own, or promoted | takes all marks of its base and all present marks |
| Copy into another song, new song made from this one | the new place gets a mark |
| Draft of a role or assistant taken over | present marks joined; a mark that the person has removed since does not come back with it |
| Merge, promotion, part taken from a candidate | join of both sides; the report names marks that came from the other side |
| Insert or delete bars, move a section | range moves with the music; bars inserted inside are marked |
| Copy, duplicate, move, offline variation | the new place gets a mark in the same step |
| Person deletes the marked track | mark goes, undo brings it back |
| Compile, chart refresh | marks stay if every marked track is found again; else `unsettled` |
| Settle unreadable or lost marks | replaced by one mark on the whole song |
| MIDI import over a song with marks | question: private as a whole, or stop; on the command line it stops unless `--mark-private` is given |
| Commit by an AI, a role, an assistant or an automatic run that lacks a mark of its base | refused, `private.marks_changed` |

## Command line

```text
studio private list   --project DIR [--branch B] [--json]
studio private add    --project DIR --kind track --tracks ID,ID,...
studio private add    --project DIR --kind section --section LABEL
studio private add    --project DIR --kind bars --start-bar A --end-bar B [--tracks ID,ID,...]
studio private add    --project DIR --kind song
studio private remove --project DIR --mark ID --confirm-visible-to-ai
studio private settle --project DIR
```

Bars count from 0 and the end isn't included, as in `studio lock add`. An option that the kind doesn't use is refused.

`remove` without the last word is refused with `private.confirm_required` and names what AI features could see. The record names who ran it, as for a cleared lock (MG-1226). A session of an assistant (MG-1226 tells it apart) can add but never remove: `private.not_a_person`.

## Codes

| Code | Meaning |
|---|---|
| `private.part` | the chosen part is private |
| `private.needs_whole_text` (stage 2) | this feature needs the whole chart, plan or score |
| `private.whole_song` | the song is private as a whole |
| `private.unreadable` | the marks can't be read or are missing |
| `private.unsettled` | a mark lost its place |
| `private.changed` (stage 2) | marks changed since this request was written; in stage 1 any mark refuses with its own code |
| `private.text` | the words of the request hold a text that was written from a song with private parts |
| `private.no_statement` | the request doesn't say what it holds |
| `private.marks_changed` | a change would remove or shrink a mark |
| `private.bad_mark` | a mark that can't be stored, for example a range without length |
| `private.not_a_person` | an assistant's session asked to remove a mark |
| `private.confirm_required` | the confirming word is missing |
| `private.no_mark` | there is no mark with this number, or nothing to settle |
| `private.draft` | the part exists only in a draft of a role or assistant; keep the draft first, then mark it |
| `private.no_json` | the JSON form of a plan can't carry the fixed line |
| `private.import` | a file goes over a song with marks and nobody said what it is |

The fixed line of plan and chart text is a comment: `// midigenesis-private: this text comes from a song with private parts`.

To an AI or assistant every one of these is shown as one code and sentence: `private.refused`, "This isn't available for this song." When the marks came, or could no longer be read, while a tool that can store was
running, the sentence "It is not known whether something was stored: look before you send the call again." follows. The person and the local record see the real code.
