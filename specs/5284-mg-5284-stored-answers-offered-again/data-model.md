# Data model: MG-5284

## Stored answer file (answers folder of the key its record lies in, outside every song)

| Name | State | Set by |
|---|---|---|
| `api-call-<n>[-k].txt` | unused | MG-5231's store; `giveBackTaken`; resolve "not held" (for a new song only when the give-back rule allows) |
| `api-call-<n>[-k].<ms>.taken.txt` | taken | `takeAnswer` when the person presses Apply on a brought-back answer, or before a fresh edit's candidate is stored (N5), after the studio marked itself running (N1); the take time `<ms>` is in the name, one rename, the later of now and this studio's mark (N9); no time readable (`api-call-<n>[-k].taken.txt` or anything but digits before `.taken.txt`): stays taken, still known to `answerName` (V3) |
| `api-call-<n>[-k].used.txt` | used | `settleTaken` after the song holds it; Cancel of the result or "Put aside"; ruling 487 (Ask, declined); a refused or cut-off text once shown |

Transitions: unused → taken → used; taken → unused (the taker's own give-back after a failed Apply or a window closed without
storing, at once, N2; or resolve "not held" by another studio: a new song's taken file only when every studio running at its take
time has ended, this studio included, MG-5277's `earliestRunningStart` (V1): look at the file, then at the running studios, then
rename exactly that file; an answer whose record can't be read counts as a new song's; otherwise it stays taken and is named); unused → used (Cancel,
"Put aside", ruling 487, shown once). Delete removes any of them (MG-5231). A read-only window makes no transition. Every name is
known to `answerName`, so "Delete all records" removes a taken file too, and the disk checks before a resend, a give-back of amounts
and a store see it (FR-015). An older version of the studio doesn't see a taken file; the newer one finds it again.

One answer is named by its key and its own name `api-call-<n>[-k]`, never by the call alone: after a lost record an old
`api-call-7.txt` and a new `api-call-7-2.txt` can lie side by side (V2). A file gets a request's state and facts only when its text's
sha256 equals the sha256 on that request's answer line; otherwise both are unknown and it can't be applied. A refused rename at a
take is `NotRenamed`, apart from `NotUnused` (another window has it) and `NotMarked` (no running mark) (V4).

## Opening line facts (call record, codes and numbers, no text, no path)

| Field | Values | When |
|---|---|---|
| `verb` | `create`, `ask`, `section_edit`, `global_change`, `brief` | every new opening line (`brief`: the brief part's requests, M4) |
| `branch` | the branch id the request was made on | every verb but `ask` and `brief` |
| `base_revision` | the song's revision id the request was made on | Section edit, Global change |
| `occurrence` | the section occurrence | Section edit |
| `lanes` | the chart's fixed lane codes (never a track name the person typed) | Section edit |
| `ticks` | `[first, last]` | Section edit |
| `fields` | the names of the permitted fields | Global change |
| `dialect` | the chart dialect | Create |

`model`, `request_sha256` and `call` are on the line already and are used. Missing on older lines: "facts unknown". A resend's opening line
carries the facts of the first opening line of the call it resends.

## UnusedAnswer (route result, read only)

Adds to MG-5231's fields: `key` (the record it lies in; every mark, rename and record line goes there), `answer` (its own name
`api-call-<n>[-k]`, V2), `verb`, `branch`, the facts above (only under V2's sha256 rule; `factsKnown` only when every fact its verb
needs is there: Create branch and dialect, Section edit branch, base revision, occurrence, lanes and ticks, Global change branch,
base revision and fields; `ask` and `brief` none), `storingIn` (the id of an incomplete
`song-stored` mark), `newSong` (the opening line says no stored song and the key's `song-stored` mark isn't complete), `taken` and `takenAt`.
`applicable` = whole, verb create, section_edit or global_change, all facts of FR-004 there, the branch is the open one (not compared
for a new song's Create), for an edit the song is unchanged since its base revision, and the check accepts it (N8).

## Song-stored mark

`projects/<key>/song-stored`, written atomically in two steps by the New song window for the key of the answer that went into the
stored song and for the window's own key (N4): "being stored in <id>" before the song is stored, then completed after it. <id> is the stored song's id; no path. A mark that names another song, or can't be read, is never
replaced while the key still has a taken answer. A completed mark ends
the key's answers being a new song's; they are then found through the mark when the song <id> opens (`storedSongAnswers`). An incomplete mark is resolved at
the next start: the id is looked for in the songs folder and among the recent songs; found with the answer's chart, the mark is
completed; found without it, or not found, the song wasn't stored and the answer is offered (N4). A mark that is there but can't be
read, or says neither step, is never taken for "no mark": the answer is shown with Apply off and the reason. The song or the songs folder is
there but can't be read: the mark is left as it is, the answer is shown, Apply off, with the reason.

## Kept line (MG-4803, in the record of the answer's key)

`in_song`, `file` or `dropped` when a brought-back answer is held by the song, saved to a file or discarded; `told` for a Question or a
declined answer once shown (not in a read-only window). No closing line is written (N6). A booked call with a kept line leaves
the open list, also when its file is stored; its amount stays booked (ruling 498).

## What the song holds (read, never written at the opening)

- Candidate details `call_record` = the request a kept candidate came from (call and request sha256); a discarded candidate counts.
- A version of the song's history on the recorded branch whose kept chart text equals the answer's chart (Create).
