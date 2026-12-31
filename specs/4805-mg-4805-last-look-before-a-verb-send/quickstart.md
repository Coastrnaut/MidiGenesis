# Quickstart: MG-4805

Run: `ctest -R "^backlog\.mg_4805\."`

| Test | Shows |
|---|---|
| `stop_during_program_check` | 0 starts, counter unchanged, `cli.stopped`; the next send starts |
| `cancel_before_api_send` | Cancel while the consent is recorded: 0 requests, nothing booked |
| `cancel_in_the_sentence_window` | the same Cancel in "Write the song from a sentence": recorded as not sent, no open send |
| `song_changed_behind_consent` | the consent stand-in changes the song: 0 requests, the reason |
| `song_changed_behind_preview` | the Claude Code preview is open while the song changes: 0 starts, the reason |
| `look_after_the_wait` | the connection asks again after its wait: 0 charged, the reservation is released |
| `cancel_during_the_wait` | Cancel while the request waits its turn: 0 requests, the journal says not sent, no open call; the next send leaves |
| `lock_set_behind_consent` | a lock set behind the consent question: 0 requests, nothing booked, the page names the lock |
| `edits_not_stored` | the newest edits can't be stored: 0 requests, the page gives the reason |
| `window_closed_during_look` | the window closes during the wait: 0 requests, closed within 5 s |
| `stop_at_the_last_look` | Stop inside the last look: 0 starts, counter unchanged, `cli.stopped` |
| `settings_changed_during_look` | the model, the consent or the network mode changes while the look runs: 0 starts, counter unchanged, the change stays stored |

Planted faults: `cancel()` without the mark; no `lastCheck` on the request; the panel's look without the comparison of the song; a Cancel always booked as uncertain; no Stop check after the look; the settings read before the look. Each turns its tests red.
