# Contract: limits and the song's cost record per page

"Limits" are those of the Provider studio (Cost and budget). "Record" is the open song's cost record; without a song workspace there is none.

| Page | Limits count | Record | A limit stops it | The entry cannot be written |
|---|---|---|---|---|
| Composer session | all runs of the window, per way | entry before sending | the run goes on offline, its log names `budget.<limit>` | as before: the run goes on offline, its log says so |
| Provider studio, Check status | all checks of the window (as before) | entry before sending | as before | "Not sent: the request could not be entered in the song's cost record; nothing was sent." |
| Models panel, Test connection | all tests of the window | entry before sending | "Not contacted: <the limit's reason>" with "nothing was sent" | "Not contacted: the request could not be entered in the song's cost record; nothing was sent." |
| Provider studio, batch | as before | not included; its own record | as before | as before |

Cost view, added to its note: "Batch requests sent from the Provider studio are not included here; the Provider studio counts them
(Cost and budget)."

Rules: no request is repeated by itself; no approval is asked or assumed on a page that did not ask before; a changed limit does not
start a count again.
