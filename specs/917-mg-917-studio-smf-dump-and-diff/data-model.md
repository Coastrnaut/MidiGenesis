# Data model: MG-917

- **Doc**: format (0-65535), ppq (1-32767), tracks[].
- **Track**: name (raw bytes of the first non-empty 0x03 meta; Latin-1 in, UTF-8 in JSON), events[] in file order.
- **Event**: tick (>= 0, absolute), kind on|off|tempo|metre|meta|ctl and values (see contract); end of track omitted.
- **Note**: [track, onset, pitch, duration, velocity, channel]; FIFO pairing per (channel, pitch) within a track;
  unmatched events ignored; list sorted by the whole tuple.
- **Maps**: tempo [[tick, usec]], metre [[tick, num, den]]; sorted sets.
- **Compare record**: notes_a, notes_b, exact, lost, added, diffs [{kind, track, count}], f1 {tp, fp, fn, precision,
  recall, f1, unmatched}, tempo_identical, metre_identical, reported, unreported, drop_items.
- **Validation rules**: write refuses decreasing ticks, channel > 15, pitch/velocity > 127, tempo >= 2^24, bad hex;
  read refuses metre payload < 2 bytes, denominator exponent > 62, tempo payload > 7 bytes.
