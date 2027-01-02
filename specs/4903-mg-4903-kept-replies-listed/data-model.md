# Data model: kept Claude Code answers

Nothing is stored. The reader makes this from files.

## CliKeptReply

| Field | From |
|---|---|
| `file` | the file that is read for the text: the answer file, or the raw output when no record names it together with an answer that can be read |
| `song` | name of the project folder (song id, or `studio-song`) |
| `kind` | `Whole`, `CutOff`, `NotUsed`, `Output`, `Failed`, `NoRecord` |
| `call` | the record's `call_number`; without a record, the number in the file name |
| `verb`, `startedAt` | the record; empty or 0 without one |
| `model`, `asked` | the record's `model`; when it has a `model_served` that differs, that one is `model` (it can be empty) and the one asked for is `asked` |
| `at` | `startedAt` as a time; without a readable one, the time of the file |

## Kind

The first row that fits wins.

| Kind | When |
|---|---|
| `Output` | the file is raw output |
| `NoRecord` | no record names the file |
| `CutOff` | the record's `failure_code` is `route.cli.reply_cut_off` |
| `NotUsed` | the record's `reply_kept` is `unused_after_cancel` |
| `Failed` | the record has any other `failure_code`, for example `cli.empty_reply` |
| `Whole` | the record's `failure_code` is empty |

## CliKeptReplies

`replies`, newest first (then by file name); `unreadableRecords`: lines and record files that can't be read; `unreadableFolders`: folders that exist and can't be read.
