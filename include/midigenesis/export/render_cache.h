#pragma once
// MG-518 playback cache (Qt-free). Immutable rendered audio keyed by everything that changes the sound: the song
// content revision (SHA-256 of the canonical composition JSON), the instrument source identity, the region and the
// render settings (including the preview mix), plus an owner scope so song, preview, candidate/proposal and stem audio
// are never interchangeable. Bounded by bytes with least-recently-used eviction; thread-safe (GUI and the MG-519
// streaming worker). Memory only: nothing is persisted, and the song stays the only source of truth.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <list>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/mixer.h"

namespace mg::exporter {

class SynthBackend;

inline constexpr std::size_t kDefaultRenderCacheBytes = 256u * 1024u * 1024u;

// SHA-256 (hex) of the canonical JSON of the composition: changes with any note, controller, program, channel, mute,
// solo, lock, tempo, meter or metadata edit.
std::string revisionHash(const Composition& c);
// Stable text of every render setting that changes the samples, plus the preview mix key.
std::string renderSettingsKey(const audio::RenderOptions& opt, const PreviewMix& mix = {});
// The instrument identity of a backend (nullptr = original oscillator). Empty when the backend has no stable name.
std::string instrumentId(const SynthBackend* backend);

struct RenderRegion {
    std::int64_t startFrame = 0;
    std::int64_t frameCount = -1;  // -1 = to the end (whole render)
    bool whole() const { return startFrame == 0 && frameCount < 0; }
    bool operator==(const RenderRegion&) const = default;
};

struct RenderKey {
    std::string scope;       // "song", "preview:<label>", "candidate:<id>", "stem:<track id>" ...
    std::string revision;    // revisionHash of the rendered composition
    std::string instrument;  // instrumentId
    RenderRegion region;
    std::string settings;    // renderSettingsKey
    std::string text() const;  // canonical concatenation (the map key)
    bool valid() const { return !scope.empty() && !revision.empty() && !instrument.empty() && !settings.empty(); }
};
RenderKey makeRenderKey(std::string scope, const Composition& c, const SynthBackend* backend, const audio::RenderOptions& opt,
                        const PreviewMix& mix = {}, RenderRegion region = {});

using AudioPtr = std::shared_ptr<const audio::Buffer>;

struct RenderCacheStats {
    std::size_t hits = 0, misses = 0, inserts = 0, evictions = 0, invalidated = 0, refused = 0;
    std::size_t bytes = 0, entries = 0, maxBytes = 0;
};

class RenderCache {
public:
    explicit RenderCache(std::size_t maxBytes = kDefaultRenderCacheBytes);
    AudioPtr find(const RenderKey& key);  // counts a hit or a miss; a hit becomes most recently used
    // Stores an immutable buffer. False (refused, nothing stored) for an invalid key, an empty buffer or a buffer
    // larger than the limit. Evicts least recently used entries to stay within the limit.
    bool insert(const RenderKey& key, AudioPtr audio);
    // Renders on a miss with `render` and stores the result; render errors are returned and never cached.
    template <typename RenderFn>
    Result<AudioPtr> getOrRender(const RenderKey& key, RenderFn&& render) {
        if (auto hit = find(key)) return hit;
        Result<audio::Buffer> r = render();
        if (!r) return r.error();
        auto p = std::make_shared<const audio::Buffer>(std::move(r.value()));
        insert(key, p);
        return p;
    }
    // Drops entries of `scope` whose revision differs from `keepRevision` (edit: the old song versions).
    std::size_t invalidateScope(const std::string& scope, const std::string& keepRevision = {});
    std::size_t invalidatePrefix(const std::string& scopePrefix);  // e.g. "candidate:" when a proposal set changes
    std::size_t invalidateInstrument(const std::string& keepInstrument = {});  // instrument source changed
    void clear();
    void setMaxBytes(std::size_t maxBytes);
    RenderCacheStats stats() const;
    static std::size_t bytesOf(const audio::Buffer& b) { return b.samples.size() * sizeof(float); }

private:
    struct Entry { RenderKey key; AudioPtr audio; std::size_t bytes; };
    using List = std::list<Entry>;
    std::size_t eraseIf(const std::function<bool(const RenderKey&)>& pred);
    void evictLocked();
    mutable std::mutex mu_;
    List lru_;  // front = most recently used
    std::unordered_map<std::string, List::iterator> index_;
    RenderCacheStats stats_;
};

}  // namespace mg::exporter
