# Data model: MG-1499

| Entity | Fields |
|--------|--------|
| TripletPassage | firstBar (0-based, default 0), bars (default 8, clipped to the song) |
| TripletVariants | lead (song), percussion (song), firstBar, bars, leadMoved, leadDropped, percussionAdded |
| TripletAudition | variants, audio (Buffer), leadStartSeconds (0), percussionStartSeconds (length of part A + 1 s) |

Refusals: `audition.no_lead`, `audition.no_beat`, `audition.bad_passage`.
