# Contract: render evidence (mg.render_evidence/1)

```cpp
namespace mg::exporter {
struct RenderFingerprint { std::string sha256; int sampleRate = 0; int channels = 0; std::uint64_t frames = 0; };
struct RenderEvidence {
    std::string backend;                  // backend.nameFor(song, options)
    std::optional<SoundFontUse> soundFont;
    RenderFingerprint first, second;
    bool reproducible = false;
    std::string reason;                   // "" when reproducible, else "the second render differs from the first"
    Json toJson() const;
};
std::string renderFingerprintSha256(const audio::Buffer& b);
Result<RenderEvidence> renderEvidence(const SynthBackend& backend, const Composition& song, const audio::RenderOptions& opt);
}
```

JSON (the core writer orders keys by name): schema "mg.render_evidence/1", backend, soundfont (null, or {name, sha256, licence}),
renders [{sha256, sample_rate, channels, frames} x 2], reproducible, reason. No paths, no time stamps.
Errors: the backend's own render error, unchanged.

The proof table of AC-1 and the name items is in [research.md](../research.md) R3.
