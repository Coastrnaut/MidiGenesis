# Data model: MG-4054

| State of the inputs | Result |
|---|---|
| primary read, journal read | as today: main = primary, `recovered-journal` = journal snapshot |
| primary read, journal fails `ws.import.journal` | main = primary; no `recovered-journal`; one warning naming the journal file; exit 0 |
| primary read, journal fails any other code | refused as today; nothing created |
| no primary, journal fails `ws.import.journal` | refused, exit 5; target folder absent |
| no primary, journal read | as today: main = journal snapshot |
