// MG-715 (R6-140) core.r6_mt_analyzers: five analyzers get a recorded verdict under transpose (+3, -5) and time_shift
// (bars +1, +4), over the 24 plan item 004 songs and the in-test score. Arguments: <plan item 004 songs dir> <verdicts.json> [--write].
//  key_estimate.notes_only / .shipped  tonic moved by k with the same scale (a tie or an undefined estimate preserved,
//                                      tied keys moved); unchanged under time_shift;
//  chord_labels       labelSpan per bar (bar 0 to the bar of the last onset) in the song's notes-only key (moved by k
//                     after transposition): status, roman and reason equal, root moved by k; bar b equals bar b + n;
//  section_boundaries songContrastSegments: unchanged under transposition, start bar moved by n under time_shift;
//  motif_finder       detectDevelopments with the first 6 notes (highest per onset) of the first non-drum track with at
//                     least 6 notes, taken by the same rule from the transformed song: occurrence onsets and types
//                     unchanged under transposition, onsets moved by the shift ticks.
// A transform the relation cannot apply (out of range, before the start) and a song without the analyzer's input are
// inapplicable cases with their reason. Qt-free, offline.
#include "mg_test_main.h"

#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/development_detector.h"
#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/theory/checkers_harmony.h"
#include "../mr_test_util.h"
#include "../mt_verdicts.h"

namespace {
using namespace mg;
using namespace mg::analysis;
namespace mr = mg::analysis::mr;

int mod12(int x) { return ((x % 12) + 12) % 12; }

struct Case {
    std::string relation;  // transpose | time_shift
    int k = 0;             // semitones
    int bars = 0;          // time_shift bars
    std::string text() const { return relation == "transpose" ? "transpose " + std::to_string(k) : "time_shift bars " + std::to_string(bars); }
};

// ---- analyzers as comparable text, given the case expectation
std::string keyText(const KeySignature& k) { return std::to_string(k.tonic) + " " + k.scale; }

struct KeyView {
    bool defined = false, tied = false;
    std::vector<KeySignature> keys;  // the key, or the tied keys
};
KeyView keyView(const Composition& c, KeyMode m) {
    KeyOptions o;
    o.mode = m;
    KeyView v;
    auto r = estimateKeyWith(c, o);
    if (!r.ok() || !r.value().defined || !r.value().key) return v;
    v.defined = true;
    v.tied = r.value().tied;
    v.keys = v.tied ? r.value().tiedKeys : std::vector<KeySignature>{*r.value().key};
    return v;
}
std::string keyViewText(const KeyView& v) {
    if (!v.defined) return "undefined";
    std::string s = v.tied ? "tied" : "key";
    for (const auto& k : v.keys) s += " [" + keyText(k) + "]";
    return s;
}
KeyView moveKeys(KeyView v, int k) {
    for (auto& x : v.keys) x.tonic = mod12(x.tonic + k);
    std::sort(v.keys.begin(), v.keys.end(), [](const KeySignature& a, const KeySignature& b) {
        return a.tonic != b.tonic ? a.tonic < b.tonic : (a.scale == "major") > (b.scale == "major");
    });
    return v;
}

int lastOnsetBar(const Composition& c) {
    Tick last = -1;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) last = std::max(last, n.start);
    return last < 0 ? -1 : c.timeMap.tickToBar(last).bar;
}
std::string labelText(const theory::SpanLabel& l, int rootShift) {
    const std::string status = l.status == theory::SpanLabel::Status::Labelled ? "labelled"
                               : l.status == theory::SpanLabel::Status::Unknown ? "unknown" : "unlabelled";
    return status + " " + l.roman + " root " + std::to_string(l.root < 0 ? -1 : mod12(l.root + rootShift)) + " " + l.reason;
}
theory::SpanLabel barLabel(const Composition& c, int bar, const KeySignature& key) {
    return theory::labelSpan(c, c.timeMap.barToTick(bar), c.timeMap.barToTick(bar + 1), key);
}

std::optional<std::vector<Note>> motifOf(const Composition& c) {
    for (const auto& t : c.tracks) {
        if (t.role == TrackRole::Drums || t.channel == kPercussionChannel) continue;
        std::map<Tick, Note> top;  // highest note per onset
        for (const auto& n : t.notes) {
            auto it = top.find(n.start);
            if (it == top.end() || n.pitch > it->second.pitch) top[n.start] = n;
        }
        if (top.size() < 6) continue;
        std::vector<Note> m;
        for (const auto& [s, n] : top) {
            m.push_back(n);
            if (m.size() == 6) break;
        }
        return m;
    }
    return std::nullopt;
}
std::optional<std::vector<std::string>> motifView(const Composition& c, Tick shift) {
    auto m = motifOf(c);
    if (!m) return std::nullopt;
    auto r = detectDevelopments(c, *m);
    if (!r.ok()) return std::vector<std::string>{"error " + r.error().code};
    std::vector<std::string> out;
    for (const auto& o : r.value().occurrences) out.push_back(std::to_string(o.startTick + shift) + " " + o.type);
    return out;
}
std::string join(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : "; ") + x;
    return s.size() > 400 ? s.substr(0, 400) + "..." : s;
}

// Applies the case; nullopt with `why` when inapplicable.
std::optional<Composition> apply(const Composition& c, const Case& k, std::string& why) {
    auto r = k.relation == "transpose" ? mr::transpose(c, k.k) : mr::shiftTime(c, mr::ShiftUnit::Bars, k.bars);
    if (!r.ok()) { why = r.error().code; return std::nullopt; }
    if (r.value().outcome == mr::CaseOutcome::Inapplicable) { why = r.value().reason; return std::nullopt; }
    return r.value().value;
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_mt_analyzers_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: r6_mt_analyzers_check <songs dir> <verdicts.json> [--write]\n");
        return 2;
    }
    const bool write = argc >= 4 && std::string(argv[3]) == "--write";
    std::vector<std::pair<std::string, Composition>> songs;
    for (auto& s : mrtest::loadSongs(argv[1])) songs.emplace_back(s.name, std::move(s.comp));
    songs.emplace_back("in_test_empty_lead", mrtest::emptyLeadScore());
    mttest::check(songs.size() == 25, "24 R6-004 songs and the in-test score loaded (" + std::to_string(songs.size()) + ")");

    mttest::Table t;
    t.suite = "analyzers";
    mg::Json names = mg::Json::array();
    for (const auto& [n, c] : songs) names.push(n);
    t.inputs["songs"] = names;
    t.inputs["transpose"] = "+3, -5";
    t.inputs["time_shift"] = "bars +1, +4";
    const std::vector<Case> cases = {{"transpose", 3, 0}, {"transpose", -5, 0}, {"time_shift", 0, 1}, {"time_shift", 0, 4}};

    for (const auto& [name, c] : songs) {
        for (const auto& k : cases) {
            const std::string where = name + " " + k.text() + ": ";
            std::string why;
            const auto out = apply(c, k, why);
            const bool tr = k.relation == "transpose";
            auto inapplicable = [&](const std::string& component) { t.at(component, k.relation).inapplicableCase(why); };
            if (!out) {
                for (const char* comp : {"key_estimate.notes_only", "key_estimate.shipped", "chord_labels", "section_boundaries", "motif_finder"})
                    inapplicable(comp);
                continue;
            }
            // key estimate, both modes
            for (auto [comp, mode] : {std::pair{"key_estimate.notes_only", KeyMode::NotesOnly}, std::pair{"key_estimate.shipped", KeyMode::Shipped}}) {
                const KeyView want = tr ? moveKeys(keyView(c, mode), k.k) : keyView(c, mode);
                const KeyView got = keyView(*out, mode);
                t.at(comp, k.relation).appliedCase(keyViewText(want) == keyViewText(got),
                                                   where + "expected " + keyViewText(want) + " got " + keyViewText(got));
            }
            // chord labels in the notes-only key
            {
                auto& v = t.at("chord_labels", k.relation);
                const KeyView kv = keyView(c, KeyMode::NotesOnly);
                const int lastBar = lastOnsetBar(c);
                if (!kv.defined || kv.tied || lastBar < 0) {
                    v.inapplicableCase(!kv.defined ? "key.undefined" : kv.tied ? "key.tied" : "no_notes");
                } else {
                    KeySignature key2 = kv.keys.front();
                    if (tr) key2.tonic = mod12(key2.tonic + k.k);
                    std::string mm;
                    for (int b = 0; b <= lastBar && mm.empty(); ++b) {
                        const std::string want = labelText(barLabel(c, b, kv.keys.front()), tr ? k.k : 0);
                        const std::string got = labelText(barLabel(*out, tr ? b : b + k.bars, key2), 0);
                        if (want != got) mm = where + "bar " + std::to_string(b) + " expected " + want + " got " + got;
                    }
                    v.appliedCase(mm.empty(), mm);
                }
            }
            // section boundaries
            {
                std::string want, got;
                for (const auto& s : songContrastSegments(c))
                    want += s.label + "@" + std::to_string(s.startBar + (tr ? 0 : k.bars)) + "+" + std::to_string(s.bars) + (s.declared ? "d " : " ");
                for (const auto& s : songContrastSegments(*out))
                    got += s.label + "@" + std::to_string(s.startBar) + "+" + std::to_string(s.bars) + (s.declared ? "d " : " ");
                t.at("section_boundaries", k.relation).appliedCase(want == got, where + "expected " + want + "got " + got);
            }
            // motif finder
            {
                auto& v = t.at("motif_finder", k.relation);
                const Tick shift = tr ? 0 : out->timeMap.barToTick(k.bars) - c.timeMap.barToTick(0);
                const auto want = motifView(c, shift);
                const auto got = motifView(*out, 0);
                if (!want || !got) v.inapplicableCase("no_motif_track");
                else v.appliedCase(*want == *got, where + "expected " + join(*want) + " got " + join(*got));
            }
        }
    }
    mttest::failures += mrtest::failures;
    return mttest::finish("r6_mt_analyzers_check", t, argv[2], write);
}
