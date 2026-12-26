# Quickstart: MG-4805

Run: `ctest -R "^backlog\.mg_4805\."`

| Test | Shows |
|---|---|
| `stop_during_program_check` | 0 starts, counter unchanged, `cli.stopped`; the next send starts |
| `cancel_before_api_send` | Cancel while the consent is recorded: 0 requests, nothing booked |
| `cancel_in_the_sentence_window` | the same Cancel in "Write the song from a sentence" |
| `song_changed_behind_consent` | the consent stand-in changes the song: 0 requests, the reason |
| `song_changed_behind_preview` | the Claude Code preview is open while the song changes: 0 starts, the reason |
| `look_after_the_wait` | the connection asks again after its wait: 0 charged, the reservation is released |

Planted faults: `cancel()` without the mark; no `lastCheck` on the request; the panel's look without the comparison of the song. Each turns its tests red.
