# Contract: count-in (MG-1573)

Qt-free, `midigenesis/midi/count_in.h`:
- `struct CountInSettings { int bars = 1; bool drums = false; }` (bars 0..2; others refused with record.count_in).
- `Result<CountInPlan> countInPlan(const Composition& song, Tick recordTick, const CountInSettings&)`:
  click composition (tempo and meter of the record position; notes from tick 0), `lengthMs`, `beats`.

`midigenesis/midi/recording.h`: `TakeCapture::start(std::int64_t originMs, BeforeOrigin rule)` with
`BeforeOrigin::AtOrigin` (default, MG-522) or `BeforeOrigin::Drop` (note-on before the origin and its note-off ignored).

Studio: `MidiRecorder::setCountIn(CountInSettings)`, `countIn()`, `setClickSink(std::function<bool(const Composition&)>)`,
`inCountIn(nowMs)`; status "Count-in: 1 bar" then "Recording into <track>"; stop during the count-in keeps nothing
("Recording stopped during the count-in"). Transport menu: "Count-in: off / 1 bar / 2 bars", "Count-in drums".

Acceptance: `backlog.cap_0204.ac01_record_with_count_in` = `mg_core_tests record_count_in_check`.
