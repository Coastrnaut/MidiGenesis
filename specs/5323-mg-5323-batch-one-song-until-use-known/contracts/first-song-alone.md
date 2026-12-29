# Contract: the first song alone

## Command: `factory run`, `rerun`, `interleave` with `--auto-usage`, and typed-in figures

- No new option, exit code or file. `--jobs` stays the most songs at once.
- Output while a song waits under this rule, one line per waiting cell:
  - one song under way: `Only one song is being made for now: this run can't tell yet how much of your five-hour usage one song takes. Cell N waits until that song has ended.`
  - K songs under way: `No further song starts for now: this run can't tell yet how much of your five-hour usage one song takes. Cell N waits until the K songs that are being made have ended.`
- `events.log`: `usage_wait_own`, cell N, attempt 0, state `waiting`, detail `<figures> estimate_five_hour=<number|none> from=<records|arm|none> going=K`.
- A booked cell that finds other songs under way: `factory.usage_headroom_five_hour`, state `paused`, exit code 4: `this run can't tell yet how much of your five-hour usage one song
  takes, and other songs are still being made; cell N was not started; this song was not sent`. `events.log` then has `usage_headroom` and `end`, cell N, state
  `pending`; the attempt folder is gone, and the next start sends the cell.
- No full reading: `factory.usage_unknown`, state `paused`, exit code 4: `no five-hour usage figure could be read before cell N; this song was not sent` (the sentence of MG-4573).

## Studio

The Run page and the ask view show the same line through `RunOptions::onWaiting` and their usual text after `onWaiting("")`.

## Library

- `UsageEstimate::full`: int, songs that came in full among `songs`.
- `bool usageKnown(const UsageEstimate&, const Arm&)`.
