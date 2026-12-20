// MG-1658: audio level per bar of the offline FluidSynth render.
#include "midigenesis/export/audio_level.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace mg::exporter {

std::string AudioLevelMeasurement::settingsText() const {
    char buf[160];
    std::snprintf(buf, sizeof buf, "%d Hz; master gain %.2f; limiter %s; tail %.1f s; all tracks", options.sampleRate, options.masterGain,
                  options.limiter ? "on" : "off", options.tailSeconds);
    return "Render: " + backend + "; SoundFont " + soundFont.name + " (" + soundFont.sha256.substr(0, 12) + "); " + buf;
}

int audioLevelBarCount(const Composition& song) {
    int bars = 0;
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes)
            if (n.duration > 0) bars = std::max(bars, song.timeMap.tickToBar(n.start).bar + 1);
    for (const auto& s : song.sections) bars = std::max(bars, s.startBar + s.bars);
    return bars;
}

std::vector<BarAudioLevel> barAudioLevels(const Composition& song, const audio::Buffer& render) {
    std::vector<BarAudioLevel> out;
    const int bars = audioLevelBarCount(song);
    const std::size_t frames = render.frames();
    const int ch = std::max(1, render.channels);
    for (int b = 0; b < bars; ++b) {
        BarAudioLevel l;
        l.bar = b;
        const double t0 = song.timeMap.tickToSeconds(song.timeMap.barToTick(b));
        const double t1 = song.timeMap.tickToSeconds(song.timeMap.barToTick(b + 1));
        const auto f0 = std::min(frames, static_cast<std::size_t>(std::llround(t0 * render.sampleRate)));
        const auto f1 = std::min(frames, static_cast<std::size_t>(std::llround(t1 * render.sampleRate)));
        double sum = 0.0;
        std::size_t count = 0;
        for (std::size_t f = f0; f < f1; ++f)
            for (int c = 0; c < ch; ++c) {
                const double s = render.samples[f * static_cast<std::size_t>(ch) + static_cast<std::size_t>(c)];
                sum += s * s;
                ++count;
            }
        const double rms = count ? std::sqrt(sum / static_cast<double>(count)) : 0.0;
        const double db = rms > 0 ? 20.0 * std::log10(rms) : kAudioLevelFloorDbfs;
        l.silent = db <= kAudioLevelFloorDbfs;
        l.dbfs = std::max(db, kAudioLevelFloorDbfs);
        out.push_back(l);
    }
    return out;
}

Result<AudioLevelMeasurement> measureAudioLevel(const Composition& song, const SynthBackend& backend, audio::RenderOptions options) {
    using R = Result<AudioLevelMeasurement>;
    std::string why;
    if (!backend.available(&why))
        return R::fail("audio_level.no_soundfont", "Audio level needs the FluidSynth render with an approved SoundFont: " +
                                                       (why.empty() ? std::string("the backend is not available") : why));
    const auto sf = backend.soundFont();
    if (!sf)
        return R::fail("audio_level.no_soundfont",
                       "Audio level needs the FluidSynth render with an approved SoundFont: the studio plays the built-in "
                       "oscillator (" + backend.name() + ")");
    options.respectMute = false;
    auto buffer = backend.render(song, options);
    if (!buffer) return R::fail("audio_level.render_failed", "Audio level not measured: " + buffer.error().message);
    AudioLevelMeasurement m;
    m.backend = backend.nameFor(song, options);
    m.soundFont = *sf;
    m.options = options;
    m.bars = barAudioLevels(song, buffer.value());
    return m;
}

}  // namespace mg::exporter
