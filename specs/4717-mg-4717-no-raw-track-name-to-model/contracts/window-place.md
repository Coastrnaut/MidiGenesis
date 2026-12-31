# Contract: the window's model-facing track words (MG-4717)

Qt-free, in mg_core (`mg::orch`).

## windowTrackWords(base, window) -> string

- Input: the base snapshot the request is built from, and a `WindowPlace` with `trackId`.
- Output: exactly one of
  - the sent name of the window's track (`SentTrackNames(base).at(i)`) when the track with `trackId` is at index `i`,
    `tracksNamed(base.tracks[i].name)` has exactly one element, the sent name has at least 3 characters and the track has no
    private part (`trackHasPrivatePart(privateMarksOf(base), trackId)`; unreadable marks count as private);
  - `track at position <i> (counted from 0)` when the track is at index `i` and any of those three conditions fails;
  - `the window's track` when no track has `trackId` (or `trackId` is 0).
- Never returns, contains or is derived from `window.track` (the name string).
- Deterministic: same base and window, same bytes.

## formatRepairIssueLines(song, draft, issues, window)

- The window place reads:
  `the window: counted from 0: section <s>; track <windowTrackWords>; counted from 1: bar <from>, beat 1 to the end of bar <to>`.
- Lines for entries are unchanged (`entryPlace`), except that a track with a private part, or whose sent name has under 3 characters, is left out like a non-unique one.
- For a song whose window track name is unique, plain, at least 3 characters and without private marks, every line is
  byte-identical to the text before MG-4717.
- `repairIssueTextSha256()` returns the new canonical hash; the canonical set includes a duplicate-name case.

## windowRequestText(base, window, repair, issues, issueLines) (full-song route request turn)

- `track`: `windowTrackWords(base, window)`.
- `task`: always `track<i>@<from>-<to>`, `i` = the position (from 0) of the track with the window's id in `base`, or
  `track@<from>-<to>` when no track has that id (or the id is 0). Never built from a name (J4717 B1). Matches
  `^track[0-9]*@[0-9]+-[0-9]+$`.
- `issues`: issue codes only, never a name.
- Every other field unchanged. For unique plain names of 3+ characters without private marks the `track` field and the issue
  lines are byte-identical to before; the `task` field is not (it never carries a name).

## windowOfSentTask(base, windows, task) -> window or none

- Output: the one window whose `windowSentTask(base, window)` equals `task`; none when no window or more than one matches.
- Every reader of a sent request (records, tool log, receipts, checkpoint, test mocks) goes back to the window this way and
  names it by the plan's key (spec FR-008).

## windowRequestTextSha256() -> string

- The SHA-256 of the first and the repair request (`windowRequestText`) of three windows of a small fixed song: a track named by
  its position, a track with a name of its own, and no track. It changes with the text.
- A full-song checkpoint holds it in its settings line as `window_request_text_sha256`. A checkpoint without it, or with another
  value, is refused with `real.checkpoint_settings_mismatch` (exit 2); nothing is sent or written.

## The program's own names and a personal word (spec FR-012, ruling 505)

| Text around the personal word "max" | Sent |
|---|---|
| `"max":`, `\"max\":` (JSON key, also in JSON inside a JSON text) | unchanged |
| `max_velocity`, `melody.max_leap` (small letters and digits joined with `_`) | unchanged |
| `MAX_LEAP`, or `KEY D_DORIAN` for the word "dorian", in a text that carries MGL or its grammar | unchanged |
| tool names, schemas, tool descriptions | unchanged (secrets, paths and e-mail addresses in a description are removed) |
| `Max`, `max`, `Song_for_Max`, `MAX_song`, `_max_`, also in a lyric, a title or a file name | `[personal]` in place of the word |
| a shared track name, `song_for_max` too | `song_for_[personal]`; an answer with it leads back to the track |
| a shared track called `max`, also as a JSON key (`"max":`) | `[personal]`; an answer with it leads back to the track. The program's own key `"max":` in the same request is replaced too |
| `max_power`, when the personal word is `max_power` itself | `[personal]` |
| `song_for_max` in free text, a title or a section label | unchanged (known limit) |

## Outbound guarantee (tested)

For any song and window, the bytes the provider receives on this route after the privacy layer contain no track name of the
song that is not the sent name of a unique track, and no name of a private-marked track (the route refuses a marked song).
Checked case-insensitively, raw and JSON-escaped, in every attempt (spec FR-007), with names withheld, with names shared and
with no privacy layer (plan, Testing), by two checks: (1) words split at every character that is not a letter or a digit (`_`
splits words, so `greta` in `song_for_greta` counts); (2) a substring search for the name in every field built from a name (the
`task` and `track` fields and the window place of each line). The `task` field also matches `^track[0-9]*@[0-9]+-[0-9]+$`.
The tool-use arm's tool results are outside this guarantee (research.md R5 rows 17c, 17e).

## Renamed track (spec AS2, AS2b)

- The window's id is still in `base` and the track there is now "Quay" (unique, plain): the words are the sent name "Quay" (a
  sent name of the base snapshot, allowed in chains b and c, aliased in chain a); the window's old name "Harbour" is never sent.
- No track in `base` has the window's id: the words are "the window's track" and the task is `track@<from>-<to>`.

## Wording

`track at position N (counted from 0)` and `the window's track` are model-facing text, not person-visible. No person-visible text
is added; if implement adds one (for example a log line), it is marked owner wording.
