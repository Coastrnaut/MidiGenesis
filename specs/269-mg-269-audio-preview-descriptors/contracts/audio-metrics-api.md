# Contract: audio family (`midigenesis/analysis/metric_registry.h`)

```cpp
struct PcmClip { int sampleRate = 22050; int channels = 2; std::vector<std::int16_t> samples; };  // interleaved
audio::RenderOptions audioPreviewOptions();                       // 22050 Hz, 1 s tail, limiter, 600 s bound
PcmClip pcmFromBuffer(const audio::Buffer& b);                   // clamp + round(x * 32767), as encodeWav16
Result<PcmClip> previewPcm(const Composition& c);                // render + quantize; render errors propagate
Result<PcmClip> decodePcm16Wav(const std::vector<std::uint8_t>& bytes);  // 16-bit PCM RIFF only
std::vector<MetricValue> computeAudioDescriptors(const PcmClip& clip);     // seven, registry order
std::vector<MetricValue> computeAudioPreviewDescriptors(const Composition& c);  // previewPcm + describe
```

- Seven specs appended after `expressive`; `metricCount()` = 110; frozen baseline unchanged.
- `metric_tool audio-describe <wav>` prints `{"metrics":[{id, raw, value, confidence, unknown}]}` for a WAV file.
- `metric_tool audio-render <fixture> <wav>` writes the fixture's 16-bit preview (exactly the samples the registry describes).
- Error codes: `audio.bad_clip` (channels not 1/2, rate out of range, sample count not a multiple of channels), `wav.*` from decoding.
