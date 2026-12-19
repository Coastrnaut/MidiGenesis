// MG-1486 playability profile: simultaneous-note limit and keyboard hand span, located by bar and note.
#include "midigenesis/analysis/playability_profile.h"

#include <algorithm>
#include <tuple>

#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

bool pitchedPart(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel;
}

std::string sourceName(theory::RangeSource s) {
    switch (s) {
        case theory::RangeSource::Program: return "program";
        case theory::RangeSource::Tuning: return "tuning";
        case theory::RangeSource::RoleDefault: break;
    }
    return "role default";
}

// Minimal number of groups covering the sorted pitches, each group spanning at most `span` semitones (greedy from the
// lowest pitch, which is minimal for covering points on a line with fixed-length intervals).
int handsNeeded(std::vector<int> pitches, int span) {
    std::stable_sort(pitches.begin(), pitches.end());  // ints: the order is total either way (unspecified-order guard)
    int groups = 0;
    std::size_t i = 0;
    while (i < pitches.size()) {
        ++groups;
        const int low = pitches[i];
        while (i < pitches.size() && pitches[i] - low <= span) ++i;
    }
    return groups;
}

}  // namespace

std::optional<HandSpan> handSpanFor(const std::string& instrument) {
    if (instrument == "acoustic_piano" || instrument == "electric_piano") return HandSpan{2, 14};
    return std::nullopt;
}

std::string playabilityKindName(PlayabilityKind k) { return k == PlayabilityKind::Polyphony ? "polyphony" : "hand span"; }

PlayabilityReport playabilityProfile(const Composition& song) {
    PlayabilityReport r;
    struct Keyed { std::size_t track; PlayabilityFinding f; };
    std::vector<Keyed> all;
    for (std::size_t ti = 0; ti < song.tracks.size(); ++ti) {
        const Track& t = song.tracks[ti];
        if (!pitchedPart(t)) continue;
        const theory::ResolvedInstrument ri = theory::instrumentInSong(song, t.role, t.program);
        const theory::InstrumentProfile& inst = *ri.profile;
        const std::optional<HandSpan> hs = handSpanFor(inst.name);
        PlayabilityPart part{t.name, inst.name, sourceName(ri.source), hs.has_value(), 0, 0};
        std::vector<const Note*> notes;
        for (const Note& n : t.notes)
            if (n.duration > 0) notes.push_back(&n);
        auto locate = [&](PlayabilityFinding& f, const Note& n) {
            f.part = t.name;
            f.tick = n.start;
            const BarPosition pos = song.timeMap.tickToBar(n.start);
            f.bar = pos.bar + 1;
            const Tick beatLen = std::max<Tick>(1, song.timeMap.ticksPerBeat(pos.bar));
            f.beat = static_cast<int>(pos.tickInBar / beatLen) + 1;
            f.pitch = n.pitch;
            f.pitchName = theory::midiPitchName(n.pitch);
            f.instrument = inst.name;
        };
        for (const Note* n : notes) {
            std::vector<int> sounding;
            for (const Note* m : notes)
                if (m->start <= n->start && n->start < m->end()) sounding.push_back(m->pitch);
            const int count = static_cast<int>(sounding.size());
            if (count > inst.maxPolyphony) {
                PlayabilityFinding f;
                f.kind = PlayabilityKind::Polyphony;
                locate(f, *n);
                f.measured = count;
                f.limit = inst.maxPolyphony;
                all.push_back({ti, f});
                ++part.polyphonyFindings;
            }
            if (hs) {
                const int need = handsNeeded(sounding, hs->semitones);
                if (need > hs->hands) {
                    PlayabilityFinding f;
                    f.kind = PlayabilityKind::HandSpan;
                    locate(f, *n);
                    f.measured = need;
                    f.limit = hs->hands;
                    f.span = hs->semitones;
                    all.push_back({ti, f});
                    ++part.handSpanFindings;
                }
            }
        }
        r.polyphonyFindings += part.polyphonyFindings;
        r.handSpanFindings += part.handSpanFindings;
        r.parts.push_back(std::move(part));
    }
    std::stable_sort(all.begin(), all.end(), [](const Keyed& a, const Keyed& b) {
        return std::tuple(a.f.tick, a.track, a.f.pitch, static_cast<int>(a.f.kind)) <
               std::tuple(b.f.tick, b.track, b.f.pitch, static_cast<int>(b.f.kind));
    });
    for (auto& k : all) r.findings.push_back(std::move(k.f));
    return r;
}

std::string playabilityText(const PlayabilityReport& report) {
    std::string out;
    for (const auto& f : report.findings) {
        out += playabilityKindName(f.kind) + " bar " + std::to_string(f.bar) + " beat " + std::to_string(f.beat) + ": " + f.part + " " +
               f.pitchName + " (";
        if (f.kind == PlayabilityKind::Polyphony)
            out += std::to_string(f.measured) + " notes sounding, " + f.instrument + " plays " + std::to_string(f.limit) + ")\n";
        else
            out += "needs " + std::to_string(f.measured) + " hands of " + std::to_string(f.span) + " semitones, " + f.instrument + " has " +
                   std::to_string(f.limit) + ")\n";
    }
    for (const auto& p : report.parts)
        out += p.part + ": " + p.instrument + " (" + p.source + "), polyphony " + std::to_string(p.polyphonyFindings) + ", hand span " +
               (p.handSpanChecked ? std::to_string(p.handSpanFindings) : std::string("not checked")) + "\n";
    out += "polyphony findings: " + std::to_string(report.polyphonyFindings) + ", hand-span findings: " + std::to_string(report.handSpanFindings) +
           "\n";
    return out;
}

}  // namespace mg::analysis
