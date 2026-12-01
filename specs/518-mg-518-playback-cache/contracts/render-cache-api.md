# Contract: render cache (MG-518)

Core `midigenesis/export/render_cache.h` (namespace `mg::exporter`):

```cpp
std::string revisionHash(const Composition& c);
std::string renderSettingsKey(const audio::RenderOptions& opt, const PreviewMix& mix = {});
std::string instrumentId(const SynthBackend* backend);
struct RenderRegion { std::int64_t startFrame = 0, frameCount = -1; bool whole() const; };
struct RenderKey { std::string scope, revision, instrument; RenderRegion region; std::string settings; std::string text() const; bool valid() const; };
RenderKey makeRenderKey(std::string scope, const Composition&, const SynthBackend*, const audio::RenderOptions&, const PreviewMix& = {}, RenderRegion = {});
using AudioPtr = std::shared_ptr<const audio::Buffer>;
class RenderCache {
    explicit RenderCache(std::size_t maxBytes = 256 MiB);
    AudioPtr find(const RenderKey&);
    bool insert(const RenderKey&, AudioPtr);
    template <class F> Result<AudioPtr> getOrRender(const RenderKey&, F&& render);
    std::size_t invalidateScope(const std::string& scope, const std::string& keepRevision = {});
    std::size_t invalidatePrefix(const std::string& scopePrefix);
    std::size_t invalidateInstrument(const std::string& keepInstrument = {});
    void clear(); void setMaxBytes(std::size_t); RenderCacheStats stats() const;
};
```

Qt `TransportService`: `std::shared_ptr<exporter::RenderCache> renderCache()`, `int loadCount() const`, `int cacheHits() const`; `renderCount()` counts real renders only.
`PreviewPlayer::loadBuffer(const audio::Buffer&)`.
