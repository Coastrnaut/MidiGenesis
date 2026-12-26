# Data model: Ctrl+C ends a song factory run

No stored format changes.

| Press | State in the program | Runner | Record of the song under way |
|---|---|---|---|
| none | - | goes on | - |
| first Ctrl+C | stop asked | no further song; halt `stopped`, `factory.stop_asked`, exit 5 | as the answer says |
| second, Ctrl+Break, window closed, SIGTERM | stop asked, end now | ends Claude Code with all it started | `uncertain`, class `ended_now`, code `cli.ended_now`; when nothing had started: `refused`, "nothing was sent"; a whole answer: as usual |
| third, or 8 s after the second | - | the program ends with all it started, exit code 5 | stays `sending`, read as `uncertain` later |
