# Data Model: MG-4253

## Remark in `post.json` (`mg.factory.post/1`)

`remarks`: optional list, absent when there is none. One entry for each filled drum row, in line order:

| Field | Type | Value |
|---|---|---|
| `code` | text | `chart.count.bar_steps` |
| `line` | whole number | line of the row in the chart |
| `message` | text | `line L: ` and the warning's text |
| `steps` | number | steps found |
| `bar` | number | steps of a bar |

Other remarks (for example `factory.tempo.felt`, MG-4204) stay in the list. A remark never holds a song.

## Event `scores` in `events.jsonl`

`data.remarks`: optional list of texts `CODE: MESSAGE`, the same rows. `factory notes` prints them under "Check remarks".

## Event `rebuild`

`data.remarks`: optional list of texts, one for each filled row; absent otherwise.

## How many replies

`Several`: the import's mark, `joined_reply` in the first attempt's `post.json`, or a `join` event. `One`: the recorded `post.json` of
attempt 1 names one of the new rules versions below. `Unknown`: all other records.

## Version of the check's rules

| Chart version | every other chart | a drum row accepted that was refused before |
|---|---|---|
| 1 | `mgchart-check/3` | `mgchart-check/7` |
| 2 | `mgchart-check/4` | `mgchart-check/8` |
| 3 | `mgchart-check/6` | `mgchart-check/9` |

## Song list row

`filledRows`: the texts of the newest `scores` event that name a filled drum row; empty for older records.
