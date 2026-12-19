// MG-1499 triplet variants audition (see triplet_audition.h).
#include "midigenesis/export/triplet_audition.h"

#include <algorithm>
#include <cstdlib>
#include <map>

namespace mg::audio {
namespace {

bool isBeat(const Track& t) { return t.role == TrackRole::Drums || t.channel == 9; }

bool isLeadCandidate(const Track& t) {
    return !isBeat(t) && t.role != TrackRole::Percussion && t.role != TrackRole::Bass && t.role != TrackRole::Pad && !t.notes.empty();
}

// Lead parts: every Lead-role part; else the first pitched part that is not bass, pad or percussion.
std::vector<std::size_t> leadParts(const Composition& c) {
    std::vector<std::size_t> out;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].role == TrackRole::Lead && !isBeat(c.tracks[i]) && !c.tracks[i].notes.empty()) out.push_back(i);
    if (out.empty())
        for (std::size_t i = 0; i < c.tracks.size(); ++i)
            if (isLeadCandidate(c.tracks[i])) return {i};
    return out;
}

int songBars(const Composition& c) {
    Tick end = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) end = std::max(end, n.end());
    if (end <= 0) return 0;
    const auto pos = c.timeMap.tickToBar(end - 1);
    return pos.bar + 1;
}

}  // namespace

Result<TripletVariants> tripletVariants(const Composition& song, const TripletPassage& passage) {
    using R = Result<TripletVariants>;
    const int total = songBars(song);
    if (passage.firstBar < 0 || passage.bars < 1 || passage.firstBar >= total)
        return R::fail("audition.bad_passage", "the passage must start inside the song (bars 1.." + std::to_string(total) + ") and last at least one bar");
    const int bars = std::min(passage.bars, total - passage.firstBar);
    const Tick a = song.timeMap.barToTick(passage.firstBar), b = song.timeMap.barToTick(passage.firstBar + bars);
    const auto leads = leadParts(song);
    if (leads.empty()) return R::fail("audition.no_lead", "the song has no lead part to move onto triplets");
    bool beat = false;
    for (const auto& t : song.tracks)
        if (isBeat(t))
            for (const auto& n : t.notes) beat = beat || (n.start >= a && n.start < b);
    if (!beat) return R::fail("audition.no_beat", "the song has no drum part in the passage to hear the variants over");

    // The passage on its own, from tick 0, with the tempo and meter at its start.
    Composition base;
    base.title = song.title + " (triplet audition)";
    base.key = song.key;
    base.timeMap = TimeMap(song.timeMap.ppq());
    base.timeMap.setTempo(0, song.timeMap.bpmAt(a));
    const auto meter = song.timeMap.meterAtBar(passage.firstBar);
    base.timeMap.setMeter(0, meter.numerator, meter.denominator);
    const Tick len = b - a;
    for (const auto& t : song.tracks) {
        Track x = t;
        x.notes.clear();
        x.controls.clear();
        x.muted = t.muted;
        x.solo = t.solo;
        for (auto n : t.notes) {
            if (n.start < a || n.start >= b) continue;
            n.start -= a;
            n.duration = std::max<Tick>(1, std::min(n.duration, len - n.start));
            x.notes.push_back(n);
        }
        base.tracks.push_back(std::move(x));
    }

    TripletVariants v;
    v.firstBar = passage.firstBar;
    v.bars = bars;
    const Tick beatTicks = base.timeMap.ticksPerBeat(0);
    const Tick third = std::max<Tick>(1, beatTicks / 3);

    // Triplet lead: nearest of beat start, +1/3, +2/3 or the next beat start (ties to the earlier); a later onset landing
    // on a taken position is dropped; lengths end at the next lead onset of the same part.
    v.lead = base;
    for (std::size_t li : leads) {
        auto& t = v.lead.tracks[li];
        std::stable_sort(t.notes.begin(), t.notes.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
        std::map<Tick, Tick> taken;  // snapped position -> original onset that took it
        std::vector<Note> out;
        for (auto n : t.notes) {
            const Tick beatStart = (n.start / beatTicks) * beatTicks;
            Tick best = beatStart;
            for (int k = 1; k <= 3; ++k) {
                const Tick cand = beatStart + (k == 3 ? beatTicks : k * third);
                if (std::llabs(cand - n.start) < std::llabs(best - n.start)) best = cand;
            }
            if (best >= len) { ++v.leadDropped; continue; }
            auto it = taken.find(best);
            if (it != taken.end() && it->second != n.start) { ++v.leadDropped; continue; }
            taken.emplace(best, n.start);
            if (best != n.start) ++v.leadMoved;
            n.start = best;
            out.push_back(n);
        }
        std::stable_sort(out.begin(), out.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
        for (std::size_t i = 0; i < out.size(); ++i) {
            Tick limit = len;
            for (std::size_t j = i + 1; j < out.size(); ++j)
                if (out[j].start > out[i].start) { limit = out[j].start; break; }
            out[i].duration = std::max<Tick>(1, std::min(out[i].duration, limit - out[i].start));
        }
        t.notes = std::move(out);
    }

    // Triplet percussion: the passage as written plus one maracas note on every triplet position.
    v.percussion = base;
    Track perc;
    perc.name = "Triplet percussion";
    perc.role = TrackRole::Percussion;
    perc.channel = 9;
    perc.program = 0;
    for (Tick beatStart = 0; beatStart < len; beatStart += beatTicks)
        for (int k = 0; k < 3; ++k) {
            const Tick s = beatStart + k * third;
            if (s >= len) break;
            Note n;
            n.start = s;
            n.duration = std::min(third, len - s);
            n.pitch = kTripletPercussionKey;
            n.velocity = k == 0 ? kTripletAccentVelocity : kTripletVelocity;
            perc.notes.push_back(n);
            ++v.percussionAdded;
        }
    v.percussion.tracks.push_back(std::move(perc));

    for (auto* c : {&v.lead, &v.percussion})
        for (auto& t : c->tracks) {
            t.id = c->allocateId();
            for (auto& n : t.notes) n.id = c->allocateId();
            t.sortEvents();
        }
    return v;
}

Result<TripletAudition> tripletAudition(const Composition& song, const TripletPassage& passage, const RenderOptions& opt) {
    using R = Result<TripletAudition>;
    auto v = tripletVariants(song, passage);
    if (!v) return v.error();
    auto lead = render(v.value().lead, opt);
    if (!lead) return lead.error();
    auto perc = render(v.value().percussion, opt);
    if (!perc) return perc.error();
    TripletAudition out;
    out.variants = std::move(v).value();
    out.audio.sampleRate = lead.value().sampleRate;
    out.audio.channels = lead.value().channels;
    out.audio.samples = lead.value().samples;
    const std::size_t gap = static_cast<std::size_t>(kTripletGapSeconds * out.audio.sampleRate) * static_cast<std::size_t>(out.audio.channels);
    out.audio.samples.insert(out.audio.samples.end(), gap, 0.0f);
    out.leadStartSeconds = 0.0;
    out.percussionStartSeconds = out.audio.seconds();
    out.audio.samples.insert(out.audio.samples.end(), perc.value().samples.begin(), perc.value().samples.end());
    return out;
}

}  // namespace mg::audio
