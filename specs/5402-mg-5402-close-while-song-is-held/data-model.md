# Data model: MG-5402

Nothing is stored. One object in memory:

| Field | Meaning |
|---|---|
| total | the waiting time that the writes share (5000 ms for a close, 250 ms when an automatic save asks for the song while a question is open) |
| spent | what they have waited together so far; never less than 0 |
| clock | milliseconds that only go forward; a test hands in its own |

States: fresh (spent 0) -> partly used -> used up (`left()` is 0: later writes try once without waiting) -> fresh again after a question, a Retry save or at the next close.
