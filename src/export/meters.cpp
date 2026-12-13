// MG-517 per-track meters: observed levels from rendered stems and the played mix.
#include "midigenesis/export/meters.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "midigenesis/export/package.h"
#include "midigenesis/export/render_cache.h"

namespace mg::exporter {

double toDbfs(double linear) {
    if (!(linear > 0.0)) return kMeterFloorDbfs;
    return std::max(kMeterFloorDbfs, 20.0 * std::log10(linear));
}

namespace {

template <typename SampleAt>
std::vector<MeterWindow> measureImpl(std::size_t frames, int channels, int windowFrames, SampleAt at) {
    std::vector<MeterWindow> out;
    if (windowFrames < 1 || channels < 1 || frames == 0) return out;
    const std::size_t wf = static_cast<std::size_t>(windowFrames);
    out.reserve((frames + wf - 1) / wf);
    for (std::size_t start = 0; start < frames; start += wf) {
        const std::size_t end = std::min(frames, start + wf);
        double peak = 0.0, sum = 0.0;
        bool clipped = false;
        const std::size_t n = (end - start) * static_cast<std::size_t>(channels);
        for (std::size_t f = start; f < end; ++f)
            for (int ch = 0; ch < channels; ++ch) {
                const double x = std::fabs(at(f * static_cast<std::size_t>(channels) + static_cast<std::size_t>(ch)));
                peak = std::max(peak, x);
                sum += x * x;
                if (x >= kClipThreshold) clipped = true;
            }
        MeterWindow w;
        w.peakDbfs = static_cast<float>(toDbfs(peak));
        w.rmsDbfs = static_cast<float>(toDbfs(std::sqrt(sum / double(n))));
        w.clipped = clipped;
        out.push_back(w);
    }
    return out;
}

const char* reasonText(Audibility a) {
    switch (a) {
        case Audibility::Muted: return "muted";
        case Audibility::PreviewMuted: return "preview muted";
        case Audibility::SoloedElsewhere: return "soloed elsewhere";
        case Audibility::Empty: return "no notes";
        case Audibility::Audible: break;
    }
    return "audible";
}

}  // namespace

std::vector<MeterWindow> measureWindows(const audio::Buffer& b, int windowFrames) {
    return measureImpl(b.frames(), b.channels, windowFrames, [&](std::size_t i) { return double(b.samples[i]); });
}

std::vector<MeterWindow> measurePcm16(const std::int16_t* pcm, std::size_t frames, int channels, int windowFrames) {
    if (!pcm) return {};
    return measureImpl(frames, channels, windowFrames, [&](std::size_t i) { return double(pcm[i]) / 32767.0; });
}

const char* meterStateName(MeterState s) {
    switch (s) {
        case MeterState::Active: return "active";
        case MeterState::Inactive: return "inactive";
        case MeterState::NotMeasured: return "not_measured";
    }
    return "inactive";
}

const TrackMeter* MeterTimeline::find(StableId id) const {
    for (const auto& t : tracks)
        if (t.track == id) return &t;
    return nullptr;
}

std::size_t MeterTimeline::bytes() const {
    std::size_t n = sizeof(*this);
    for (const auto& t : tracks) n += sizeof(t) + t.windows.capacity() * sizeof(MeterWindow) + t.error.capacity();
    return n;
}

Composition stemComposition(const Composition& song, const PreviewMix& mix, StableId track) {
    Composition c = applyPreviewMix(song, mix);
    for (auto& t : c.tracks) {
        t.solo = false;
        if (t.id != track) t.muted = true;  // track order (and so the stereo position) is unchanged
    }
    return c;
}

Result<MeterTimeline> measureTrackMeters(const Composition& song, const PreviewMix& mix, const audio::RenderOptions& opt,
                                         const SynthBackend* backend, double windowSeconds, RenderCache* cache) {
    using R = Result<MeterTimeline>;
    if (!(windowSeconds > 0.0) || !std::isfinite(windowSeconds)) return R::fail("meters.bad_window", "meter window must be positive");
    const int wf = static_cast<int>(std::lround(windowSeconds * opt.sampleRate));
    if (wf < 1) return R::fail("meters.bad_window", "meter window is shorter than one sample");
    MeterTimeline tl;
    tl.sampleRate = opt.sampleRate;
    tl.windowFrames = wf;
    tl.instrument = backend ? backend->nameFor(song, opt) : std::string(audio::kInstrumentSetId);
    audio::RenderOptions stemOpt = opt;
    stemOpt.limiter = false;     // per-track level before the master limiter
    stemOpt.respectMute = true;  // the other tracks are muted in the stem input
    for (const auto& t : song.tracks) {
        TrackMeter m;
        m.track = t.id;
        m.reason = audibility(song, t.id, mix);
        if (m.reason != Audibility::Audible) {
            m.state = MeterState::Inactive;
            tl.tracks.push_back(std::move(m));
            continue;
        }
        const Composition stem = stemComposition(song, mix, t.id);
        auto renderStem = [&] { return backend ? backend->render(stem, stemOpt) : audio::render(stem, stemOpt); };
        Result<AudioPtr> buf = Result<AudioPtr>::fail("meters.no_render", "not rendered");
        const RenderKey key = makeRenderKey("stem:" + std::to_string(t.id), stem, backend, stemOpt);
        if (cache && key.valid()) {
            buf = cache->getOrRender(key, renderStem);
        } else if (auto r = renderStem()) {
            buf = AudioPtr(std::make_shared<const audio::Buffer>(std::move(r.value())));
        } else {
            buf = Result<AudioPtr>(r.error());
        }
        if (!buf) {
            m.state = MeterState::NotMeasured;
            m.error = buf.error().code;
            tl.tracks.push_back(std::move(m));
            continue;
        }
        m.state = MeterState::Active;
        m.windows = measureWindows(*buf.value(), wf);
        for (const auto& w : m.windows) m.peakDbfs = std::max(m.peakDbfs, w.peakDbfs);
        for (float s : buf.value()->samples)
            if (std::fabs(double(s)) >= kClipThreshold) ++m.clippedSamples;
        m.windows.shrink_to_fit();
        tl.tracks.push_back(std::move(m));
    }
    return tl;
}

const char* meterModeName(MeterMode m) { return m == MeterMode::Device ? "device" : "logical"; }

const char* meterModeLabel(MeterMode m) {
    return m == MeterMode::Device
               ? "Meters: peak/RMS dBFS measured from the rendered audio at the device playhead (not loudness)"
               : "Meters follow the logical playhead (no audio device): peak/RMS dBFS measured from the rendered audio, "
                 "not from device output (not loudness)";
}

const TrackLevel* MeterReading::find(StableId id) const {
    for (const auto& t : tracks)
        if (t.track == id) return &t;
    return nullptr;
}

void MeterFollower::resetClips() {
    clip_.clear();
    masterClip_ = false;
    lastWindow_ = -1;
}

MeterReading MeterFollower::read(const MeterTimeline& t, const std::vector<MeterWindow>& master, double seconds, MeterMode mode,
                           bool advancing) {
    MeterReading r;
    r.valid = true;
    r.mode = mode;
    r.position = std::max(0.0, seconds);
    const double ws = t.windowSeconds();
    const long long cur = ws > 0 ? static_cast<long long>(std::floor(r.position / ws)) : 0;
    // Windows passed since the previous read: (lastWindow_, cur] going forward, only cur otherwise.
    const long long from = !advancing ? cur + 1 : (lastWindow_ >= 0 && cur >= lastWindow_) ? lastWindow_ + 1 : cur;
    auto level = [&](const std::vector<MeterWindow>& w, bool& latch) {
        MeterLevel l;
        for (long long i = std::max(0LL, from); i <= cur && i < static_cast<long long>(w.size()); ++i)
            if (w[static_cast<std::size_t>(i)].clipped) latch = true;
        if (cur >= 0 && cur < static_cast<long long>(w.size())) {
            const MeterWindow& x = w[static_cast<std::size_t>(cur)];
            l.sounding = !x.silent();
            if (l.sounding) {
                l.peakDbfs = x.peakDbfs;
                l.rmsDbfs = x.rmsDbfs;
            }
        }
        l.clipLatched = latch;
        return l;
    };
    r.master = level(master, masterClip_);
    for (const auto& m : t.tracks) {
        TrackLevel tl;
        tl.track = m.track;
        tl.state = m.state;
        tl.reason = m.reason;
        tl.error = m.error;
        if (m.state == MeterState::Active) tl.level = level(m.windows, clip_[m.track]);
        r.tracks.push_back(std::move(tl));
    }
    lastWindow_ = cur;
    return r;
}

std::string meterText(const MeterLevel& l) {
    std::string s;
    if (!l.sounding) s = "silent";
    else {
        char buf[64];
        std::snprintf(buf, sizeof buf, "%.1f dBFS peak, %.1f dBFS RMS", double(l.peakDbfs), double(l.rmsDbfs));
        s = buf;
    }
    if (l.clipLatched) s += " CLIP";
    return s;
}

std::string meterText(const TrackLevel& l) {
    switch (l.state) {
        case MeterState::Inactive: return std::string("Inactive: ") + reasonText(l.reason);
        case MeterState::NotMeasured: return "Not measured: " + l.error;
        case MeterState::Active: break;
    }
    return meterText(l.level);
}

}  // namespace mg::exporter
