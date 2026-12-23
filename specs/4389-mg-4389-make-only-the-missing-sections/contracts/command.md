# Contract: `midigenesis_ws compose DIR --continue BRANCH` (MG-4389)

`--continue BRANCH` takes the draft that a time stop named. It goes with `--time-limit`, `--rounds`, `--progress`, `--json` and `--min-free-mb`. Song options (`--brief`, `--preset`, `--seed`, `--tempo`, `--key`, `--form`, `--title`) may be repeated and must ask for the same song.

## At the stop (one line more than today, after the list)

`continue it with: midigenesis_ws compose DIR --continue BRANCH` · JSON: `continue_with` with the same text.

When nothing could be stored: `this song cannot be continued: REASON. The draft is kept; to finish the song, compose again with a higher limit`. JSON: `continue_with` null and `continue_reason`.

## Answer

| Case | Text | Exit |
|---|---|---|
| complete | today's lines of a compose, then `added N parts to draft BRANCH: ` and the parts, joined per track; `sections finished before are unchanged: 1, 2`; `the review did not run, because it can change finished sections; add --rounds 1 to run it on a draft of its own` | 0 |
| stopped again | as at the first stop, with the shorter list | 9 |
| a part was left out | `left out: Lead, bars 33-40: this track has notes there already` and `NOT COMPLETE` | 5 |
| continued already | `this draft was continued already: BRANCH2. Nothing was written` | 0 |

JSON: the form of a compose (`mg.fullsong.report/1` inside), and `continued_branch`, `added_parts`, `left_out_parts`. `provider_calls` is 0.

## Refusals (nothing is written)

| Code | Text | Exit |
|---|---|---|
| `compose.continue.branch` | `BRANCH is not a draft that a time limit stopped. Stopped drafts in this folder: …` (or `none`) | 2 |
| `compose.continue.no_record` | `BRANCH was stopped by an earlier version of MidiGenesis that did not keep the request. Compose again` | 5 |
| `compose.continue.request` | `the stopped song was asked for with seed 7, but the command says 8. To write another song, leave out --continue` | 5 |
| `compose.continue.program` | `this version of MidiGenesis writes another song from this request, so new parts would not fit the finished ones. Continue with the version that began it, or compose again` | 5 |
| `compose.continue.form` | `the sections of BRANCH were changed since the stop (…), so the list of missing parts no longer fits` | 5 |
| `compose.continue.ai` | `the missing parts of BRANCH would come from an AI. Sending them needs your approval of the exact texts, and this version cannot ask for it. Nothing was sent` | 5 |
| `ws.service.locked` | today's text | 7 |

`no_record` applies when the draft carries the marks of a whole-song draft but no record exists; if that cannot be told from the draft, `compose.continue.branch` is used.

## Page (`docs/cli/README.md`)

The command's row, "Composing a song with revision rounds" (a paragraph "Continue a song that the time limit stopped"), the list of exit codes, and one sentence: the request of a stopped song, with its brief as it was read, is stored in the song folder and goes with it into an archive.
