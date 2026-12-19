# Data model: MG-1487

- **PartFill**: part (track name); slots (occupied slots in the phrase); fills (busiest part's empty slots it occupies).
- **PhraseInterlock**: firstBar, lastBar (1-based, inclusive, after clipping); busiest (track name, "" when no part);
  busiestSlots; phraseSlots; unionSlots; known (bool); share (0..1 when known); reason (when unknown);
  songBusiest (whole-song busiest part, same rule over every onset); others (PartFill per other part in track order).
- Refusal `interlock.bad_phrase`: firstBar < 1, bars < 1, a song with no positive-length note, or firstBar after the
  song's last bar.
