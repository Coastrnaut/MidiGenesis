# Data model

Report `mg.bench.loopback/1`; fields in [contracts/report.md](contracts/report.md).

States: **measured** (device path and round trip, no stand-in), or **not measured** (a reason, no round trip; a stand-in block
only when a stand-in was used).

Rules: notes sent = back + lost; p50 <= p95 <= max; jitter figures are 0 or more; figures are by nearest rank.
