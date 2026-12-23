# Data model: MG-4104

- Stored network mode: settings key `network/mode` (`offline`, `local`, `remote`); absent = never stored (old route).
- Offline check: true when the key is present and loads as Offline (an invalid value loads as Offline).
- Refusal: code `net.offline`; message names Models > Network mode, Local only or Approved remote.
