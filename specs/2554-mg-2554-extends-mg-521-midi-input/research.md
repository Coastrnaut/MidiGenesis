# Research: MG-2554

- Decision: identity by (channel 16, pitch n mod 128, velocity 1 + n div 128) for n < 256. Rationale: each note is
  unique without SysEx (which the MG-521 input path does not decode). Alternative: SysEx sequence numbers (rejected).
- Decision: delay = handling time on the check's clock minus its send time. Rationale: the input's driver timestamp has
  another zero (device open); one clock for both ends avoids conversion. Same idea as MG-1434's latency.
- Decision: p95 by nearest rank on the delays of received notes, whole ms (ceil(0.95 n)-th smallest).
- Decision: settle 500 ms after the last send; spacing 10 ms. Rationale: sources use up to 64 notes; with 20 ms as the
  late limit, 500 ms catches very late notes without a long wait.
- Decision: refuse while the output plays (MG-523 `playing()`), the check is never mixed with a song.
- Decision: the mock output port gains an optional observer called for every successful send, so a test can wire it
  to a mock input's `inject` as a loopback (with an optional delay or drop in the test).
