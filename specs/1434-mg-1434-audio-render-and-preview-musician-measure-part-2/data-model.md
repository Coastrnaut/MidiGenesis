# Data Model: MG-1434

- **Reconnect mode**: bool on the input service; default off; set by the recorder (on while armed).
- **Chosen name**: string; the only name a reconnect opens; cleared by turnOff; replaced by choose.
- **Latency samples**: ring of at most 32 non-negative ms values for the chosen name; median in whole ms (lower median for even counts);
  empty → "not measured yet".
- **Reconnect count**: number of automatic reopens since the last explicit choice.

State: Connected → (unplug / presence miss) → Lost → [reconnect on and the name listed] → Connected (reason "reconnected");
Lost → [reconnect off] stays Lost until choose.
