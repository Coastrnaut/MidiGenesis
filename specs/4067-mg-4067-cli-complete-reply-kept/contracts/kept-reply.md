# Contract: kept Claude Code replies (MG-4067)

| Run end | Stream | Response | reply file | stream file | reply_kept |
|---|---|---|---|---|---|
| exited | any | as today | as today | when not ok | - |
| idle_timeout / timeout | complete success result | ok, the result text | yes | no | complete_after_end |
| cancelled | complete success result | failure `cli.cancelled` (as today) | yes | yes | unused_after_cancel |
| idle_timeout / timeout / cancelled | no complete result | the run's failure (as today) | no | yes | - |
| not started | - | the refusal | no | no | - |

One start per send in every row; nothing is sent again by itself.
