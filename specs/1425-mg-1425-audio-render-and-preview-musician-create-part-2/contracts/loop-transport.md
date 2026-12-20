# Contract: loop transport (MG-1425)

Core (`midigenesis/midi/output_schedule.h`):
- `std::vector<TimedMessage> scheduleLoopPass(const Composition& c, double loopStart, double loopEnd);` empty when `loopEnd - loopStart < 0.001`.

Preview (`midigenesis/qt/playback.h`, `transport.h`):
- `bool PcmSource::queuePcmAtLoopStart(QByteArray pcm);` false when not looping, streaming, empty or a different frame size; `int swapsApplied() const;`
  `bool hasQueuedPcm() const;`
- `Status TransportService::queueAtNextLoopStart(TransportOwner owner, const QString& contentKey, const Composition& c,
  const audio::RenderOptions& opt = {}, const exporter::SynthBackend* backend = nullptr);` errors `transport.not_owner`, `transport.no_loop`,
  `transport.swap_unsupported`, `transport.empty`, render errors. After the swap, `claimAndLoad` with that key is a no-op (no re-render).

External (`midigenesis/qt/midi_devices.h`):
- `Status MidiOutputService::playLoop(const Composition& c, double loopStart, double loopEnd);` errors `midi.no_output`, `midi.bad_loop`, `midi.empty`.
- `Status MidiOutputService::queueLoopChange(const Composition& c);` error `midi.not_looping`; applied at the next wrap.
- `bool looping() const; int loopPasses() const;`

Tests: `gui.transport.swap_at_next_loop_start` → `mg_qt_tests test_loop_transport swapAtNextLoopStart`;
`gui.transport.external_midi_loop` → `mg_qt_tests test_loop_transport externalMidiLoop`.
