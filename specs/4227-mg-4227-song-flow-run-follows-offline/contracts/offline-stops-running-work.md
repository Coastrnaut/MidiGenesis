# Contract: Offline stops running studio work (MG-4227)

| Path | When | Result |
| --- | --- | --- |
| Composer run with a handed-in provider (song flow, resume) | stored network settings differ from the run's | run cancelled once; no further request; status "Offline stopped the run; the results that arrived are kept." (mode Offline) or "The network settings changed while the run was going." (other change), then the cancel status |
| Same run | settings stored again unchanged | run goes on |
| Studio factory route | each send while the studio's stored mode is Offline | refused `net.offline` (policy refused), no program started, not resent |
| Command-line factory route | any send | unchanged |
| Studio provider chain (layer 2) | each request after Offline is stored, signal or not | refused `net.offline` by the adapter, nothing sent |

The `net.offline` message is MG-4104's: it says how to go online again (Models > Network mode).
