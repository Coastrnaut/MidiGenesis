// MG-2034: artifact repeatability contracts and threshold text. See midigenesis/analysis/artifact_contract.h.
#include "midigenesis/analysis/artifact_contract.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <tuple>

#include "midigenesis/core/score.h"
#include "midigenesis/midi/smf.h"

namespace mg::analysis {

const std::vector<ArtifactContract>& artifactContracts() {
    static const std::vector<ArtifactContract> kContracts = {
        {"mid", "canonical_notes", "per track, notes sorted by start, pitch, duration, velocity and channel; tempo, meter and key changes"},
        {"json", "byte_identical", "every byte"},
        {"mgl", "byte_identical", "every byte"},
        {"csv", "byte_identical", "every byte"},
        {"txt", "byte_identical", "every byte"},
    };
    return kContracts;
}

namespace {

using NoteKey = std::tuple<Tick, int, Tick, int, int>;  // start, pitch, duration, velocity, channel

struct Canon {
    std::vector<std::vector<NoteKey>> tracks;
    std::vector<std::pair<Tick, std::uint32_t>> tempos;
    std::vector<std::tuple<int, int, int>> meters;
    std::vector<std::tuple<int, int, std::string>> keys;
    std::string error;
};

Canon canonOf(const std::vector<std::uint8_t>& bytes) {
    Canon k;
    auto smf = midi::readSmf(bytes);
    if (!smf.ok()) {
        k.error = "not a readable MIDI file: " + smf.error().message;
        return k;
    }
    midi::ImportReport report;
    auto c = midi::smfToComposition(smf.value(), report);
    if (!c.ok()) {
        k.error = "MIDI file not importable: " + c.error().message;
        return k;
    }
    for (const auto& t : c.value().tracks) {
        std::vector<NoteKey> notes;
        for (const auto& n : t.notes) notes.emplace_back(n.start, n.pitch, n.duration, n.velocity, t.channel);
        std::stable_sort(notes.begin(), notes.end());
        k.tracks.push_back(std::move(notes));
    }
    for (const auto& t : c.value().timeMap.tempos()) k.tempos.emplace_back(t.tick, t.microsPerQuarter);
    for (const auto& m : c.value().timeMap.meters()) k.meters.emplace_back(m.bar, m.numerator, m.denominator);
    k.keys.emplace_back(0, c.value().key.tonic, c.value().key.scale);
    for (const auto& kc : c.value().keyChanges) k.keys.emplace_back(kc.bar, kc.key.tonic, kc.key.scale);
    return k;
}

std::string fixed(double v, int decimals) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*f", decimals, v);
    return buf;
}

}  // namespace

ArtifactComparison compareArtifacts(const std::string& kind, const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b) {
    ArtifactComparison out;
    const auto& list = artifactContracts();
    const auto it = std::find_if(list.begin(), list.end(), [&](const ArtifactContract& x) { return x.kind == kind; });
    if (it == list.end()) {
        out.difference = "no repeatability contract for kind " + kind;
        return out;
    }
    out.contract = it->contract;
    if (it->contract == "byte_identical") {
        const std::size_t n = std::min(a.size(), b.size());
        std::size_t i = 0;
        while (i < n && a[i] == b[i]) ++i;
        if (i == n && a.size() == b.size()) out.repeatable = true;
        else out.difference = "bytes differ at offset " + std::to_string(i);
        return out;
    }
    const Canon x = canonOf(a), y = canonOf(b);
    if (!x.error.empty() || !y.error.empty()) {
        out.difference = !x.error.empty() ? "first copy " + x.error : "second copy " + y.error;
        return out;
    }
    if (x.tracks.size() != y.tracks.size()) {
        out.difference = "track count " + std::to_string(x.tracks.size()) + " vs " + std::to_string(y.tracks.size());
        return out;
    }
    for (std::size_t t = 0; t < x.tracks.size(); ++t)
        if (x.tracks[t] != y.tracks[t]) {
            const auto& p = x.tracks[t];
            const auto& q = y.tracks[t];
            std::size_t i = 0;
            while (i < p.size() && i < q.size() && p[i] == q[i]) ++i;
            out.difference = "track " + std::to_string(t) + ": notes differ at note " + std::to_string(i);
            return out;
        }
    if (x.tempos != y.tempos) out.difference = "tempo changes differ";
    else if (x.meters != y.meters) out.difference = "meter changes differ";
    else if (x.keys != y.keys) out.difference = "key changes differ";
    else out.repeatable = true;
    return out;
}

ThresholdText thresholdText(double value, double threshold, int decimals) {
    ThresholdText out;
    out.relation = value < threshold ? "below" : value > threshold ? "above" : "at";
    int d = std::clamp(decimals, 0, 6);
    while (d < 6 && value != threshold && fixed(value, d) == fixed(threshold, d)) ++d;
    out.decimals = d;
    out.text = fixed(value, d) + " (threshold " + fixed(threshold, std::clamp(decimals, 0, 6)) + ", " + out.relation + ")";
    return out;
}

}  // namespace mg::analysis
