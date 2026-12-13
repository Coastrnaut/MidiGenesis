// MG-1427: see loop_audition.h.
#include "midigenesis/export/loop_audition.h"

#include <cmath>
#include <utility>

namespace mg::exporter {

Result<LoopAudition> renderLoopAudition(const Composition& song, const transport::LoopRegion& region, int passes, int semitones,
                                        const audio::RenderOptions& options) {
    using R = Result<LoopAudition>;
    auto plan = transport::planLoopPasses(region, passes);
    if (!plan) return plan.error();
    auto heard = transport::transposedAudition(song, region, semitones);
    if (!heard) return heard.error();

    LoopAudition out;
    out.passes = std::move(plan).take();
    out.audio.sampleRate = options.sampleRate;
    double total = 0;
    for (const auto& p : out.passes) total += p.endSeconds - p.startSeconds;
    if (total > options.maxSeconds)
        return R::fail("audio.too_long", "the audition lasts longer than " + std::to_string(std::lround(options.maxSeconds / 60.0)) + " minutes");

    std::vector<float> repeated;  // pass 2; every later pass has the same samples
    for (const auto& p : out.passes) {
        if (p.number > 2) {
            out.audio.samples.insert(out.audio.samples.end(), repeated.begin(), repeated.end());
            continue;
        }
        Composition part = heard.value();
        for (Track& t : part.tracks) std::erase_if(t.notes, [&](const Note& n) { return n.start < p.start || n.start >= p.end; });
        const auto first = static_cast<std::size_t>(std::llround(p.startSeconds * options.sampleRate));
        const auto frames = static_cast<std::size_t>(std::llround(p.endSeconds * options.sampleRate)) - first;
        auto sound = audio::renderRegion(part, options, first, frames);
        if (!sound) return sound.error();
        std::vector<float> samples = std::move(sound.value().samples);
        samples.resize(frames * 2, 0.0f);  // silence after the last note of the pass
        out.audio.samples.insert(out.audio.samples.end(), samples.begin(), samples.end());
        if (p.number == 2) repeated = std::move(samples);
    }
    return out;
}

}  // namespace mg::exporter
