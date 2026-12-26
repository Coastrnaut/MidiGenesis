# Data model

No stored form changes.

| Item | Meaning | Rule |
|---|---|---|
| Sentence about the call | plain words that go with a cancelled result | empty when it isn't known whether a request went out |
| Window state | open, sending, asked, stopping, closed | sending → asked → sending (Keep, Enter, Escape) or stopping (Stop); stopping → closed when the send has ended; asked → open when the send ends by itself |
