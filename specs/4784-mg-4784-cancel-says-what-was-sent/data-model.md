# Data Model: Cancel says when a request had already been sent

| Where | Field | Meaning | Rule |
|---|---|---|---|
| Result of a verb send (memory) | request left | the request had gone out when the send was cancelled | false unless the connection says so |
| Outcome event of a send in the sentence window (`mg.chart.repair.event/1`) | `request_left` | as above | written only with status `cancelled`, and only as `true`; missing means not known or not sent |
| Open send (memory) | request left | read from the event | false when the field is missing |

The status names and the rule that a cancelled send stays open until the person closes it don't change.
