# Contract: streaming preview (MG-519)

Core `midigenesis/export/audio.h`:

```cpp
inline constexpr std::size_t kToEnd = static_cast<std::size_t>(-1);
Result<std::size_t> renderFrames(const Composition&, const RenderOptions&);              // audio.bad_rate, audio.too_long
Result<Buffer> renderRegion(const Composition&, const RenderOptions&, std::size_t first, std::size_t count);
```

Core `midigenesis/export/streaming.h` (namespace `mg::exporter`): `StreamOptions`, `StreamStats`, `ReadResult`, `ChunkStream` (`start`, `cancel`, `read`, `position`, `totalFrames`, `running`, `stats`, `waitFor`, `maxBufferedFrames`), `makeSongStream(c, opt, so)`.

Qt:
- `PcmSource::setStream(std::shared_ptr<exporter::ChunkStream>)`, `streaming()`, `stream()`.
- `PreviewPlayer::loadStreaming(const Composition&, const audio::RenderOptions&, exporter::StreamOptions = {})`.
- `TransportService::setStreamingThreshold(double seconds)`, `streamingThreshold()`, `isStreaming()`, `streamStats()`.
- `MeterService::measure` returns the error `meters.streaming` for streamed audio.
