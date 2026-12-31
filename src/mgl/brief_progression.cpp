// MG-2269: the brief's chord progression against the chords the plan places (specs/2269-mg-2269-mgl-plan-and-diagnostics-system-guard-part-1-
// of-2-continued). Advisory notes only; Qt-free.
#include "midigenesis/mgl/brief_progression.h"

#include <algorithm>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/theory/theory.h"

namespace mg::mgl {

namespace {

constexpr std::size_t kMaxBarNotes = 32;
constexpr const char* kNothing = "mgl.sem.brief_no_progression";
constexpr const char* kBar = "mgl.sem.brief_progression_bar";

bool has(const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }

bool sameTriad(const std::string& a, const std::string& b) {
    if (a == b) return true;
    const auto majorOrMinor = [](const std::string& c) { return c == "major" || c == "minor"; };
    return (a == "power" && majorOrMinor(b)) || (b == "power" && majorOrMinor(a));
}

}  // namespace

std::string triadClass(const std::vector<int>& intervals) {
    std::vector<int> v;
    for (int i : intervals) v.push_back(((i % 12) + 12) % 12);
    if (has(v, 4)) return has(v, 8) && !has(v, 7) ? "augmented" : "major";
    if (has(v, 3)) return has(v, 6) && !has(v, 7) ? "diminished" : "minor";
    if (has(v, 2) || has(v, 5)) return "suspended";
    if (has(v, 7)) return "power";
    return "";
}

std::vector<Diagnostic> checkProgressionAgainstBrief(const Document& doc, const std::optional<KeySpec>& key,
                                                     const std::vector<std::string>& progression) {
    std::vector<Diagnostic> out;
    const auto note = [&](const char* code, std::string message, std::string path, SourceLocation loc) {
        Diagnostic d;
        d.severity = Severity::Note;
        d.code = code;
        d.message = std::move(message);
        d.path = std::move(path);
        d.location = loc;
        out.push_back(std::move(d));
    };
    std::optional<KeySignature> sig;
    if (key)
        if (auto pc = theory::pitchClassFromName(key->tonic); pc.ok() && theory::findScale(key->mode).ok()) sig = KeySignature{pc.value(), key->mode};
    if (progression.empty() || !sig) {
        note(kNothing, std::string(progression.empty() ? "progression" : "key") + " not stated in the brief, so no chord was compared", "", doc.loc);
        return out;
    }
    auto timeline = buildTimeline(doc);
    if (!timeline.ok()) return out;  // the plan's own time and harmony errors are reported by validation
    const auto harmony = realizeHarmony(doc, *timeline.timeline);
    if (!harmony.ok()) return out;
    if (harmony.spans.empty()) {
        note(kNothing, "the plan states no chords, so no chord was compared", "", doc.loc);
        return out;
    }
    int lastBar = 0;
    for (const auto& s : doc.sections) lastBar += std::max(0, s.bars);
    if (doc.sections.empty()) lastBar = harmony.spans.back().bar;
    // Flat spelling in the flat keys (by the tonic of the relative major for minor modes).
    const bool minorMode = sig->scale == "minor" || sig->scale == "aeolian";
    const int majorTonic = (sig->tonic + (minorMode ? 3 : 0)) % 12;
    const bool flats = majorTonic == 5 || majorTonic == 10 || majorTonic == 3 || majorTonic == 8 || majorTonic == 1 || majorTonic == 6;
    const auto harmonyLoc = [&](const std::string& name) {
        for (const auto& h : doc.harmonies)
            if (h.name == name) return h.loc;
        return doc.loc;
    };
    const int asks = static_cast<int>(progression.size());
    std::size_t differing = 0;
    for (int bar = 1; bar <= std::min(asks, lastBar); ++bar) {
        const std::string& roman = progression[static_cast<std::size_t>(bar - 1)];
        const std::string path = "/progression/" + std::to_string(bar - 1);
        auto asked = theory::romanToChord(roman, *sig);
        if (!asked.ok()) {
            note(kBar, "bar " + std::to_string(bar) + ": the brief's '" + roman + "' is not a roman numeral, so the bar was not compared", path, doc.loc);
            continue;
        }
        const auto at = std::find_if(harmony.spans.begin(), harmony.spans.end(), [&](const ChordSpan& s) { return s.bar == bar; });
        const bool placed = at != harmony.spans.end();
        if (placed && asked.value().root == at->root) {
            const auto chord = theory::makeChord(at->root, at->quality);
            if (chord.ok() && sameTriad(triadClass(asked.value().quality.intervals), triadClass(chord.value().quality.intervals))) continue;
        }
        if (++differing > kMaxBarNotes) continue;
        note(kBar, "bar " + std::to_string(bar) + ": the brief asks for " + asked.value().symbol(flats) + " (" + roman + "), the plan has " +
                       (placed ? at->symbol : std::string("no chord there")),
             path, placed ? harmonyLoc(at->harmony) : doc.loc);
    }
    if (differing > kMaxBarNotes)
        note(kBar, std::to_string(differing - kMaxBarNotes) + " more bars differ from the brief's progression", "/progression", doc.loc);
    if (asks > lastBar)
        note(kBar, (asks == lastBar + 1 ? "bar " + std::to_string(asks) + " of the brief's progression is"
                                        : "bars " + std::to_string(lastBar + 1) + " to " + std::to_string(asks) + " of the brief's progression are") +
                       " not reached: the plan ends after bar " + std::to_string(lastBar),
             "/progression", doc.loc);
    return out;
}

}  // namespace mg::mgl
