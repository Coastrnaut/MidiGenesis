# Run of 2026-12-21 13:06 EST

`ctest --preset agent-ninja-release -V -R backlog.cap_0315.ac04_loopback_latency_jitter`: passed, 3.6 s.

- No device was named, and then a device that does not exist: the report says "not measured", gives the reason and holds no
  latency figure.
- Stand-in with known delays of 4, 6, ... 24 ms: p50, p95, max and jitter come out as calculated by hand, under `stand_in`,
  with `measured` false. With 3 notes lost, 3 lost and 6 back are reported.

**No round trip was measured on a real device.** This machine has no loopback cable or loopback driver that the bench may
use; nothing was installed for it. A person with one runs the program with `--output NAME --input NAME`
([quickstart](../quickstart.md)).
