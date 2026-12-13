// MG-518 playback cache: immutable rendered audio keyed by revision, instrument, region and settings.
#include "midigenesis/export/render_cache.h"

#include <cstdio>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"

namespace mg::exporter {

std::string revisionHash(const Composition& c) { return sha256Hex(toJson(c).dump()); }

std::string renderSettingsKey(const audio::RenderOptions& opt, const PreviewMix& mix) {
    char buf[160];
    std::snprintf(buf, sizeof buf, "sr=%d;tail=%.17g;gain=%.17g;lim=%d;max=%.17g;mute=%d", opt.sampleRate, opt.tailSeconds,
                  opt.masterGain, opt.limiter ? 1 : 0, opt.maxSeconds, opt.respectMute ? 1 : 0);
    return std::string(buf) + ";mix=" + mix.key();
}

std::string instrumentId(const SynthBackend* backend) {
    if (!backend) return audio::kInstrumentSetId;
    return backend->name();
}

std::string RenderKey::text() const {
    return scope + '\x1f' + revision + '\x1f' + instrument + '\x1f' + std::to_string(region.startFrame) + ':' +
           std::to_string(region.frameCount) + '\x1f' + settings;
}

RenderKey makeRenderKey(std::string scope, const Composition& c, const SynthBackend* backend, const audio::RenderOptions& opt,
                        const PreviewMix& mix, RenderRegion region) {
    RenderKey k;
    k.scope = std::move(scope);
    k.revision = revisionHash(c);
    k.instrument = backend ? backend->nameFor(c, opt) : instrumentId(nullptr);
    k.region = region;
    k.settings = renderSettingsKey(opt, mix);
    return k;
}

RenderCache::RenderCache(std::size_t maxBytes) { stats_.maxBytes = maxBytes; }

AudioPtr RenderCache::find(const RenderKey& key) {
    std::lock_guard lk(mu_);
    auto it = index_.find(key.text());
    if (it == index_.end()) {
        ++stats_.misses;
        return nullptr;
    }
    lru_.splice(lru_.begin(), lru_, it->second);
    ++stats_.hits;
    return it->second->audio;
}

bool RenderCache::insert(const RenderKey& key, AudioPtr audio) {
    std::lock_guard lk(mu_);
    if (!key.valid() || !audio || audio->samples.empty()) { ++stats_.refused; return false; }
    const std::size_t bytes = bytesOf(*audio);
    if (bytes > stats_.maxBytes) { ++stats_.refused; return false; }
    const std::string k = key.text();
    if (auto it = index_.find(k); it != index_.end()) {
        stats_.bytes -= it->second->bytes;
        lru_.erase(it->second);
        index_.erase(it);
    }
    lru_.push_front(Entry{key, std::move(audio), bytes});
    index_[k] = lru_.begin();
    stats_.bytes += bytes;
    ++stats_.inserts;
    evictLocked();
    stats_.entries = lru_.size();
    return true;
}

void RenderCache::evictLocked() {
    while (stats_.bytes > stats_.maxBytes && !lru_.empty()) {
        Entry& e = lru_.back();
        stats_.bytes -= e.bytes;
        index_.erase(e.key.text());
        lru_.pop_back();
        ++stats_.evictions;
    }
    stats_.entries = lru_.size();
}

std::size_t RenderCache::eraseIf(const std::function<bool(const RenderKey&)>& pred) {
    std::lock_guard lk(mu_);
    std::size_t n = 0;
    for (auto it = lru_.begin(); it != lru_.end();) {
        if (pred(it->key)) {
            stats_.bytes -= it->bytes;
            index_.erase(it->key.text());
            it = lru_.erase(it);
            ++n;
        } else {
            ++it;
        }
    }
    stats_.invalidated += n;
    stats_.entries = lru_.size();
    return n;
}

std::size_t RenderCache::invalidateScope(const std::string& scope, const std::string& keepRevision) {
    return eraseIf([&](const RenderKey& k) { return k.scope == scope && (keepRevision.empty() || k.revision != keepRevision); });
}

std::size_t RenderCache::invalidatePrefix(const std::string& prefix) {
    return eraseIf([&](const RenderKey& k) { return k.scope.compare(0, prefix.size(), prefix) == 0; });
}

std::size_t RenderCache::invalidateInstrument(const std::string& keep) {
    return eraseIf([&](const RenderKey& k) { return keep.empty() || k.instrument != keep; });
}

void RenderCache::clear() { eraseIf([](const RenderKey&) { return true; }); }

void RenderCache::setMaxBytes(std::size_t maxBytes) {
    std::lock_guard lk(mu_);
    stats_.maxBytes = maxBytes;
    evictLocked();
}

RenderCacheStats RenderCache::stats() const {
    std::lock_guard lk(mu_);
    return stats_;
}

}  // namespace mg::exporter
