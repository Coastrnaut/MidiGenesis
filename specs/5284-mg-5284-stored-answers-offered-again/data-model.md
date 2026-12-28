# Data model: MG-5284

## Stored answer file (answers folder of the key its record lies in, outside every song)

| Name | State | Set by |
|---|---|---|
| `api-call-<n>[-k].txt` | unused | MG-5231's store; `giveBackTaken`; resolve "not held" (for a new song only when the give-back rule allows) |
| `api-call-<n>[-k].<ms>.taken.txt` | taken | `takeAnswer` when the person presses Apply on a brought-back answer, or before a fresh edit's candidate is stored (N5), after the studio marked itself running (N1); the take time `<ms>` is in the name, one rename (N9); no time readable: stays taken |
| `api-call-<n>[-k].used.txt` | used | `settleTaken` after the song holds it; Cancel of the result or "Put aside"; ruling 487 (Ask, declined); a refused or cut-off text once shown |

Transitions: unused → taken → used; taken → unused (the taker's own give-back after a failed Apply or a window closed without
storing, at once, N2; or resolve "not held" by another studio: a new song's taken file only when every studio running at its take
time has ended, MG-5277's `earliestRunningStart`; otherwise it stays taken and is named); unused → used (Cancel,
"Put aside", ruling 487, shown once). Delete removes any of them (MG-5231). A read-only window makes no transition. Every name is
known to `answerName`, so "Delete all records" removes a taken file too, and the disk checks before a resend, a give-back of amounts
and a store see it (FR-015). An older version of the studio doesn't see a taken file; the newer one finds it again.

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

`model`, `request_sha256` and `call` are on the line already and are used. Missing on older lines: "facts unknown".

## UnusedAnswer (route result, read only)

Adds to MG-5231's fields: `key` (the record it lies in; every mark, rename and record line goes there), `verb`, `branch`, the facts
above, `newSong` (the opening line says no stored song and the key's `song-stored` mark isn't complete), `taken` and `takenAt`.
`applicable` = whole, verb create, section_edit or global_change, all facts of FR-004 there, the branch is the open one (not compared
for a new song's Create), for an edit the song is unchanged since its base revision, and the check accepts it (N8).

## Song-stored mark

`projects/<key>/song-stored`, written atomically in two steps by the New song window for the key of the answer that went into the
stored song and for the window's own key (N4): "being stored in <id>" before the song is stored, then completed after it. <id> is the stored song's id; no path. A completed mark ends
the key's answers being a new song's; they are then found through the mark when the song <id> opens. An incomplete mark is resolved at
the next start: the id is looked for in the songs folder and among the recent songs; found with the answer's chart, the mark is
completed; found without it, or not found, the song wasn't stored and the answer is offered (N4).

## Kept line (MG-4803, in the record of the answer's key)

`in_song`, `file` or `dropped` when a brought-back answer is held by the song, saved to a file or discarded; `told` for a Question or a
declined answer once shown (not in a read-only window). No closing line is written (N6). A booked call with a kept line leaves
the open list, also when its file is stored; its amount stays booked (ruling 498).

## What the song holds (read, never written at the opening)

- Candidate details `call_record` = the request a kept candidate came from (call and request sha256); a discarded candidate counts.
- A version of the song's history on the recorded branch whose kept chart text equals the answer's chart (Create).
