# Data Model: MG-2554

- `midi::loopback::Probe { int index; std::uint32_t packed; std::int64_t sentMs; }` (note-on only).
- `midi::loopback::Arrival { std::uint32_t packed; std::int64_t atMs; }` (every message the input delivered).
- `midi::loopback::Report { std::string output, input; int sent, received, lost, reordered, late, duplicates, other;
  std::optional<int> p95DelayMs; bool stoppedByLoss; std::string stopReason; Verdict verdict; }`,
  `Verdict { Ok, Slow, Failed }`; invariant received + lost == sent; late <= received.
- Constants: kDefaultNotes 64, kMaxNotes 256, kSpacingMs 10, kSettleMs 500, kLateMs 20, channel index 15.
- `qt::MidiLoopbackCheck` states: Idle -> Running -> Idle; emits `finished(Report)`.
