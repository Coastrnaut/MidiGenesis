# Data model: The approval of a batch names what a restart costs (MG-4397)

No stored data changes: `run.json`, `consent.json`, `cells.json`, `cells/NNN/request.txt` and every record keep their fields and bytes.

| State of a song | Start the same batch again | Rerun this song |
|---|---|---|
| not tried | sent | refused: it has no attempt yet |
| finished, held, refused, failed | not sent | sent again as a new attempt; costs again |
| uncertain | not sent | sent again after a question in the window; may cost twice |
| stopped by the safety check | not sent | refused with the same text |
