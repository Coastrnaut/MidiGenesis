# Contract: the window's model-facing track words (MG-4717)

Qt-free, in mg_core (`mg::orch`).

## windowTrackWords(base, window) -> string

- Input: the base snapshot the request is built from, and a `WindowPlace` with `trackId`.
- Output: exactly one of
  - the sent name of the window's track (`SentTrackNames(base).at(i)`) when the track with `trackId` is at index `i` and
    `tracksNamed(base.tracks[i].name)` has exactly one element;
  - `track at position <i> (counted from 0)` when that name matches 2+ tracks;
  - `the window's track` when no track has `trackId` (or `trackId` is 0).
- Never returns, contains or is derived from `window.track` (the name string).
- Deterministic: same base and window, same bytes.

## formatRepairIssueLines(song, draft, issues, window)

- The window place reads:
  `the window: counted from 0: section <s>; track <windowTrackWords>; counted from 1: bar <from>, beat 1 to the end of bar <to>`.
- Lines for entries are unchanged (`entryPlace`).
- For a song whose window track name is unique and plain, every line is byte-identical to the text before MG-4717.
- `repairIssueTextSha256()` returns the new canonical hash; the canonical set includes a duplicate-name case.

## windowRequestText(base, window, repair, issues, issueLines) (full-song route request turn)

- `track`: `windowTrackWords(base, window)`.
- `task`: `keyName(<words>)@<from>-<to>` for the sent name; for the two neutral forms `track<i>@<from>-<to>` and
  `track@<from>-<to>`.
- Every other field unchanged. For unique plain names the JSON is byte-identical to before.

## Outbound guarantee (tested)

For any song and window, the bytes the provider receives on this route after the privacy layer contain no track name of the
song that is not the sent name of a unique track, and no name of a private-marked track (the route refuses a marked song).

## Wording

`track at position N (counted from 0)` and `the window's track` are model-facing text, not person-visible. No person-visible text
is added; if implement adds one (for example a log line), it is marked owner wording.
