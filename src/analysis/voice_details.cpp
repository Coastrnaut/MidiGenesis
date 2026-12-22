// MG-2700: the voice-leading details. See include/midigenesis/theory/voice_details.h. It sits in this folder because it
// counts with the same private helpers as the voice.* metrics.
#include "midigenesis/theory/voice_details.h"

#include <algorithm>
#include <cstdlib>
#include <tuple>
#include <utility>

#include "metric_families.h"
#include "midigenesis/theory/preprocess_v2.h"
#include "midigenesis/theory/theory.h"

namespace mg::theory {
namespace {

using analysis::detail::isPitched;
using analysis::detail::pitchedNotes;
using analysis::detail::pitchedOnsets;
using analysis::detail::soundingAt;

const Track& trackAt(const Composition& c, int index) { return c.tracks[static_cast<std::size_t>(index)]; }

std::vector<int> pitchesAt(const Track& track, Tick tick) {
    std::vector<int> out;
    for (const Note& n : track.notes)
        if (n.duration > 0 && n.start <= tick && tick < n.end()) out.push_back(n.pitch);
    return out;
}

// A parallel inside one part that moves from one power chord to the next.
bool isIntendedParallel(const Composition& c, const Finding& f) {
    if (f.ruleId != "vl.parallel_fifths" && f.ruleId != "vl.parallel_octaves_unisons") return false;
    if (f.tracks.size() != 2 || f.tracks[0] != f.tracks[1]) return false;
    const Track& track = trackAt(c, f.tracks[0]);
    const Tick from = f.evidence["from"]["tick"].asInt(f.tick);
    return isPowerChord(pitchesAt(track, from)) && isPowerChord(pitchesAt(track, f.tick));
}

struct Part {
    int track = 0;
    int median = 0;
    std::vector<std::vector<int>> sounding;  // per moment the sounding pitches, ascending
};

std::vector<Part> pitchedParts(const Composition& c, const std::vector<Tick>& moments) {
    std::vector<Part> parts;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        if (!isPitched(c.tracks[i])) continue;
        const auto notes = pitchedNotes(c.tracks[i]);
        if (notes.empty()) continue;
        std::vector<int> pitches;
        for (const Note* n : notes) pitches.push_back(n->pitch);
        std::stable_sort(pitches.begin(), pitches.end());  // ints: the order is total either way (unspecified-order guard)
        parts.push_back({static_cast<int>(i), pitches[(pitches.size() - 1) / 2], soundingAt(moments, notes)});
    }
    return parts;
}

int nearestDistance(const std::vector<int>& a, const std::vector<int>& b) {
    int nearest = 128;
    for (int x : a)
        for (int y : b) nearest = std::min(nearest, std::abs(x - y));
    return nearest;
}

PartPair comparePair(const Composition& c, const Part& higher, const Part& lower) {
    PartPair pair;
    pair.higherTrack = higher.track;
    pair.lowerTrack = lower.track;
    pair.higher = trackAt(c, higher.track).name;
    pair.lower = trackAt(c, lower.track).name;
    pair.ordered = higher.median != lower.median;
    double distances = 0.0;
    for (std::size_t k = 0; k < higher.sounding.size(); ++k) {
        const std::vector<int>& high = higher.sounding[k];
        const std::vector<int>& low = lower.sounding[k];
        if (high.empty() || low.empty()) continue;
        ++pair.moments;
        const int gap = high.front() - low.back();
        if (pair.ordered && gap < 0) ++pair.crossings;
        distances += pair.ordered ? gap : nearestDistance(high, low);
    }
    if (pair.moments == 0) return pair;
    pair.meanDistance = distances / static_cast<double>(pair.moments);
    if (pair.ordered) pair.crossingShare = static_cast<double>(pair.crossings) / static_cast<double>(pair.moments);
    return pair;
}

std::vector<PartPair> comparePairs(const Composition& c) {
    const std::vector<Tick> moments = pitchedOnsets(c);
    const std::vector<Part> parts = pitchedParts(c, moments);
    std::vector<PartPair> pairs;
    for (std::size_t i = 0; i < parts.size(); ++i)
        for (std::size_t j = i + 1; j < parts.size(); ++j) {
            const bool secondIsHigher = parts[j].median > parts[i].median;
            pairs.push_back(comparePair(c, secondIsHigher ? parts[j] : parts[i], secondIsHigher ? parts[i] : parts[j]));
        }
    // each pair of tracks occurs once, so the order is total; stable_sort states it (unspecified-order guard)
    std::stable_sort(pairs.begin(), pairs.end(), [](const PartPair& a, const PartPair& b) {
        return std::tie(a.higherTrack, a.lowerTrack) < std::tie(b.higherTrack, b.lowerTrack);
    });
    return pairs;
}

KeySignature keyAtBar(const Composition& c, int barFromOne) {
    KeySignature key = c.key;
    int since = -1;
    for (const KeyChange& change : c.keyChanges)
        if (change.bar <= barFromOne - 1 && change.bar >= since) {
            key = change.key;
            since = change.bar;
        }
    return key;
}

LeadingToneUse leadingToneUse(const Composition& c) {
    LeadingToneUse use;
    for (const MetricFinding& f : checkVoiceLeadingMetric(c).findings) {
        if (f.ruleId != "metric.voice.unresolved_leading_tone") continue;
        const KeySignature key = keyAtBar(c, f.bar);
        const int pitch = static_cast<int>(f.witness["pitch"].asInt());
        if (hasLeadingTone(key.scale) && pc(pitch) == pc(key.tonic + 11)) {
            ++use.applies;
            continue;
        }
        ++use.leftOut;
        const std::string name = spellPitchClass(key.tonic, false) + " " + key.scale;
        if (std::find(use.keysLeftOut.begin(), use.keysLeftOut.end(), name) == use.keysLeftOut.end()) use.keysLeftOut.push_back(name);
    }
    return use;
}

Json numberOrNull(const std::optional<double>& v) { return v ? Json(*v) : Json(); }
Json count(std::size_t n) { return Json(static_cast<std::int64_t>(n)); }

}  // namespace

std::string voiceStyleName(VoiceStyle style) { return style == VoiceStyle::PowerChords ? "power_chords" : "none"; }

std::optional<VoiceStyle> voiceStyleFromName(const std::string& name) {
    if (name == "none") return VoiceStyle::None;
    if (name == "power_chords") return VoiceStyle::PowerChords;
    return std::nullopt;
}

bool hasLeadingTone(const std::string& scaleName) {
    if (scaleName == "minor") return true;
    const auto scale = findScale(scaleName);
    if (!scale.ok()) return false;
    const std::vector<int>& steps = scale->intervals;
    return std::find(steps.begin(), steps.end(), 11) != steps.end();
}

bool isPowerChord(const std::vector<int>& pitches) {
    if (pitches.size() < 2) return false;
    const auto onlyRootAndFifth = [&](int root) {
        return std::all_of(pitches.begin(), pitches.end(), [&](int p) { return pc(p - root) == 0 || pc(p - root) == 7; });
    };
    // The root is one of the notes; with the fifth in the bass it is not the lowest one.
    return std::any_of(pitches.begin(), pitches.end(), onlyRootAndFifth);
}

Result<VoiceDetails> voiceDetails(const Composition& c, VoiceStyle style) {
    const auto passage = voicedPassageFromComposition(c);
    if (!passage.ok()) return Result<VoiceDetails>(passage.error());
    VoiceDetails d;
    d.style = style;
    for (const PassageVoice& voice : passage.value().voices) {
        const std::size_t lines = separateSep1(voice).size();
        if (lines > 1) d.splitParts.push_back({voice.track, voice.name, lines});
    }
    VoiceCheckOptions options;
    options.definitionsVersion = 2;
    auto report = checkVoiceLeading(passage.value(), options);
    if (!report.ok()) return Result<VoiceDetails>(report.error());
    d.voice = std::move(report).take();
    if (style == VoiceStyle::PowerChords) {
        std::vector<Finding> kept;
        for (Finding& f : d.voice.findings) (isIntendedParallel(c, f) ? d.intended : kept).push_back(std::move(f));
        d.voice.findings = std::move(kept);
    }
    d.pairs = comparePairs(c);
    d.leadingTone = leadingToneUse(c);
    return d;
}

Json voiceDetailsJson(const VoiceDetails& d) {
    Json splits = Json::array();
    for (const SplitPart& s : d.splitParts) {
        Json o = Json::object();
        o["track"] = Json(s.track);
        o["name"] = Json(s.name);
        o["lines"] = count(s.lines);
        splits.push(o);
    }
    Json intended = Json::array();
    for (const Finding& f : d.intended) intended.push(findingToJson(f));
    Json pairs = Json::array();
    for (const PartPair& p : d.pairs) {
        Json o = Json::object();
        o["higher"] = Json(p.higher);
        o["higher_track"] = Json(p.higherTrack);
        o["lower"] = Json(p.lower);
        o["lower_track"] = Json(p.lowerTrack);
        o["ordered"] = Json(p.ordered);
        o["moments"] = count(p.moments);
        o["crossings"] = p.ordered ? count(p.crossings) : Json();
        o["crossing_share"] = numberOrNull(p.crossingShare);
        o["mean_distance"] = numberOrNull(p.meanDistance);
        pairs.push(o);
    }
    Json keys = Json::array();
    for (const std::string& k : d.leadingTone.keysLeftOut) keys.push(Json(k));
    Json leading = Json::object();
    leading["applies"] = count(d.leadingTone.applies);
    leading["left_out"] = count(d.leadingTone.leftOut);
    leading["keys_left_out"] = keys;
    Json out = Json::object();
    out["schema"] = Json(kVoiceDetailsSchema);
    out["style"] = Json(voiceStyleName(d.style));
    out["split_parts"] = splits;
    out["voice"] = reportToJson(d.voice);
    out["intended"] = intended;
    out["pairs"] = pairs;
    out["leading_tone"] = leading;
    return out;
}

}  // namespace mg::theory
