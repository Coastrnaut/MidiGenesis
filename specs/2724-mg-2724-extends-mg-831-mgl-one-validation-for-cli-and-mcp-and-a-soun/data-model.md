# Data model: MG-2724

- PickupTarget (plan): length (as written, e.g. "1/4"), ticks (score ticks).
- Pickup part (report): requested {length, ticks}, realised_ticks, downbeat_tick, first_note_tick (integer or null),
  margin_ticks (integer or null), sounds_before_downbeat (true only when a first note exists and is before the downbeat).
