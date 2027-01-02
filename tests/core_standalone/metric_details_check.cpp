// MG-2997 metric details (spec specs/2997-mg-2997-cap-evaluation-metrics-metric-details-eng). Songs are built in code.
// Every result is checked by one validator written here, independent of the product's detail code: the common fields
// and their presence, raw/value/unknown equal to computeAllMetrics (the values of `analyze --all`), and each family
// section recomputed from the song by this file's own loops. Modes:
//   harmony   (backlog.mg_2997.ac01_contributing_tracks): piano, bass and drums with eight chord events list piano and
//             bass with their roles and overlap times and "song chord events" count 8; with no chord events the source is
//             "none" and the value unknown ("no chord map").
//   form      (backlog.mg_2997.ac02_repeated_blocks_cap): an AABA song (8-bar sections) lists the three A runs (1->9,
//             9->25, 1->25) with the tracks sounding in each statement, covered/non-empty bars = raw; a 300-bar song gives
//             cap_reached true and compared [1, 256]; a song with one non-empty bar is unknown ("fewer than two non-empty
//             bars") with null raw and value and no block or covered bar.
//   alignment (backlog.mg_2997.ac03_signed_track_span): a bass that starts with the kick gives a positive excess for
//             (Bass, Drums), a pad that avoids the drums a negative one, span [1, 16]; --track Bass keeps only Bass-led
//             pairs and their mean; an unknown name and a track for another metric are refused (analysis.details.track);
//             an unknown id is refused (analysis.details.unknown_metric); a one-bar song is unknown ("song shorter than 2
//             bars") with null raw and value, no pair and no mean.
//   grid      (backlog.mg_2997.ac04_sampled_coverage): a 32-bar song whose last onset is in bar 30 reports 30 of 32 bars
//             sampled (480 slots), share 0.938; a song with one part is unknown ("fewer than two parts with notes") with null
//             raw, value, sampled bars, slots and share.
//   planted   (backlog.mg_2997.ac01_planted): the validator rejects six mutated results (raw changed, a contributing
//             track dropped, cap_reached cleared on the 300-bar song, one pair's sign flipped, coverage share changed, a
//             required field omitted), each for the mutated field; a forced mismatch gives analysis.details.parity; each
//             of the four details of a 200-bar, 16-track song takes under 1 s (SC-003, best of three runs).
// Usage: metric_details_check <harmony|form|alignment|grid|planted>.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_details.h"
#include "midigenesis/analysis/metric_registry.h"

using namespace mg;
using analysis::MetricValue;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

constexpr Tick kBar = 1920;  // 4/4 at 480 ticks per quarter (the TimeMap default)
constexpr Tick kSlot = 120;  // a sixteenth

Note note(Tick start, Tick duration, int pitch) {
    Note n;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    return n;
}

Track track(const std::string& name, TrackRole role, int channel = 0) {
    Track t;
    t.name = name;
    t.role = role;
    t.channel = channel;
    return t;
}

ChordEvent chord(Tick start, const std::string& symbol, int root, std::vector<int> pcs) {
    ChordEvent ch;
    ch.start = start;
    ch.duration = kBar;
    ch.symbol = symbol;
    ch.root = root;
    ch.pitchClasses = std::move(pcs);
    return ch;
}

std::string name(const Composition& c, std::size_t i) { return c.tracks[i].name.empty() ? "Track " + std::to_string(i + 1) : c.tracks[i].name; }
bool pitched(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }
bool near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }

const MetricValue* registryValue(const std::vector<MetricValue>& all, const std::string& id) {
    for (const auto& v : all)
        if (v.id == id) return &v;
    return nullptr;
}

// ---------------- the validator ----------------
// Problems are "<field>: <what>", so a planted case can be matched to the field it mutated.
using Problems = std::vector<std::string>;

void harmonyProblems(const Composition& c, const Json& d, Problems& out) {
    struct Row { std::size_t index; Tick overlap; Tick tone; };
    std::vector<Row> want;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        if (!pitched(c.tracks[i])) continue;
        Row r{i, 0, 0};
        for (const auto& n : c.tracks[i].notes)
            for (const auto& ch : c.chords) {
                const Tick a = std::max(n.start, ch.start), b = std::min(n.start + n.duration, ch.start + ch.duration);
                if (b <= a) continue;
                r.overlap += b - a;
                bool tone = false;
                for (int p : ch.pitchClasses) tone = tone || ((n.pitch - p) % 12 + 12) % 12 == 0;
                if (tone) r.tone += b - a;
            }
        if (r.overlap > 0) want.push_back(r);
    }
    const Json& got = d["tracks"];
    if (!got.isArray() || got.size() != want.size()) {
        out.push_back("tracks: " + std::to_string(got.isArray() ? got.size() : 0) + " listed, expected " + std::to_string(want.size()));
    } else {
        for (std::size_t k = 0; k < want.size(); ++k) {
            const Json& g = got.asArray()[k];
            const auto& w = want[k];
            if (g["name"].asString() != name(c, w.index) || g["role"].asString() != roleName(c.tracks[w.index].role) ||
                g["overlap_ticks"].asInt(-1) != w.overlap || g["chord_tone_ticks"].asInt(-1) != w.tone ||
                !near(g["chord_tone_share"].asDouble(-1), double(w.tone) / double(w.overlap), 1e-12))
                out.push_back("tracks: entry " + std::to_string(k) + " " + g.dump() + " differs from " + name(c, w.index));
        }
    }
    const Json& s = d["chord_source"];
    if (c.chords.empty()) {
        if (s["kind"].asString() != "none") out.push_back("chord_source: kind should be none");
    } else {
        std::vector<const ChordEvent*> evs;
        for (const auto& ch : c.chords) evs.push_back(&ch);
        std::stable_sort(evs.begin(), evs.end(), [](const ChordEvent* a, const ChordEvent* b) { return a->start < b->start; });
        Tick end = 0;
        for (auto* ch : evs) end = std::max(end, ch->start + ch->duration);
        const int span = c.timeMap.tickToBar(end - 1).bar - c.timeMap.tickToBar(evs.front()->start).bar + 1;
        if (s["kind"].asString() != "song chord events" || s["count"].asInt(-1) != std::int64_t(c.chords.size()) ||
            s["first"].asString() != evs.front()->symbol || s["last"].asString() != evs.back()->symbol || s["span_bars"].asInt(-1) != span)
            out.push_back("chord_source: " + s.dump());
    }
}

std::set<int> onsetBars(const Composition& c, std::size_t ti) {
    std::set<int> bars;
    for (const auto& n : c.tracks[ti].notes)
        if (n.duration > 0 && n.start >= 0) bars.insert(int(n.start / kBar));
    return bars;
}

void formProblems(const Composition& c, const Json& d, Problems& out) {
    Tick last = -1;
    for (const auto& t : c.tracks)
        if (pitched(t))
            for (const auto& n : t.notes)
                if (n.duration > 0) last = std::max(last, n.start);
    const int songBars = last < 0 ? 0 : int(last / kBar) + 1;
    const int compared = std::min(songBars, analysis::kFormMaxBars);
    if (d["song_bars"].asInt(-1) != songBars) out.push_back("song_bars: " + d["song_bars"].dump());
    if (d["compared_bars"].asInt(-1) != compared) out.push_back("compared_bars: " + d["compared_bars"].dump());
    if (!d["cap_reached"].isBool() || d["cap_reached"].asBool() != (songBars > analysis::kFormMaxBars)) out.push_back("cap_reached: " + d["cap_reached"].dump());
    Json comparedRange = Json::array();
    if (compared > 0) {
        comparedRange.push(1);
        comparedRange.push(compared);
    }
    if (!(d["compared"] == comparedRange)) out.push_back("compared: " + d["compared"].dump());
    std::set<int> nonEmpty;
    for (const auto& t : c.tracks)
        if (pitched(t))
            for (const auto& n : t.notes)
                if (n.duration > 0 && n.start / kBar < compared) nonEmpty.insert(int(n.start / kBar));
    if (d["nonempty_bars"].asInt(-1) != std::int64_t(nonEmpty.size())) out.push_back("nonempty_bars: " + d["nonempty_bars"].dump());
    std::set<int> covered;
    if (!d["blocks"].isArray()) return;
    for (const auto& b : d["blocks"].asArray()) {
        const int a = int(b["statement_start_bar"].asInt()) - 1, len = int(b["length_bars"].asInt()), lag = int(b["lag_bars"].asInt());
        if (len < 2 || lag < 2 || b["repeat_start_bar"].asInt() != a + lag + 1) out.push_back("blocks: inconsistent block " + b.dump());
        for (int q = 0; q < len; ++q) {
            if (nonEmpty.count(a + q)) covered.insert(a + q);
            if (nonEmpty.count(a + lag + q)) covered.insert(a + lag + q);
        }
        for (const auto& [key, first] : {std::pair<const char*, int>{"tracks_statement", a}, {"tracks_repeat", a + lag}}) {
            Json want = Json::array();
            for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
                const auto bars = onsetBars(c, ti);
                auto it = bars.lower_bound(first);
                if (it != bars.end() && *it < first + len) want.push(name(c, ti));
            }
            if (!(b[key] == want)) out.push_back("blocks: " + std::string(key) + " " + b[key].dump() + " expected " + want.dump());
        }
    }
    if (d["covered_bars"].asInt(-1) != std::int64_t(covered.size())) out.push_back("covered_bars: " + d["covered_bars"].dump() + " but the blocks cover " + std::to_string(covered.size()));
    if (d["raw"].isNumber() && !nonEmpty.empty() && d["raw"].asDouble() != double(covered.size()) / double(nonEmpty.size()))
        out.push_back("raw: not covered / non-empty bars");
}

// The alignment pairs, recomputed: parts = tracks with >= 8 distinct onsets; ordered pairs (A pitched, B another part);
// share = A onsets with a B onset within ppq/8; reference = mean share against B shifted by k = 1..n-1 whole bars.
struct Pair { std::size_t lead, other; double share, reference; };

double shareOf(const std::vector<Tick>& a, const std::vector<Tick>& b, Tick w) {
    std::size_t hit = 0;
    for (Tick t : a) {
        bool found = false;
        for (Tick x : b) found = found || (x >= t - w && x <= t + w);
        hit += found;
    }
    return double(hit) / double(a.size());
}

std::vector<Pair> alignmentPairs(const Composition& c, int bars) {
    std::vector<std::size_t> parts;
    std::vector<std::vector<Tick>> ons;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        std::set<Tick> s;
        for (const auto& n : c.tracks[i].notes)
            if (n.duration > 0) s.insert(n.start);
        if (s.size() < 8) continue;
        parts.push_back(i);
        ons.emplace_back(s.begin(), s.end());
    }
    const Tick w = std::max<Tick>(1, c.timeMap.ppq() / 8);
    std::vector<Pair> out;
    for (std::size_t a = 0; a < parts.size(); ++a) {
        if (!pitched(c.tracks[parts[a]])) continue;
        for (std::size_t b = 0; b < parts.size(); ++b) {
            if (a == b) continue;
            double ref = 0;
            for (int k = 1; k < bars; ++k) {
                std::vector<Tick> shifted;
                for (Tick t : ons[b]) shifted.push_back(Tick((t / kBar + k) % bars) * kBar + std::min<Tick>(t % kBar, kBar - 1));
                ref += shareOf(ons[a], shifted, w);
            }
            out.push_back({parts[a], parts[b], shareOf(ons[a], ons[b], w), ref / double(bars - 1)});
        }
    }
    return out;
}

void alignmentProblems(const Composition& c, const Json& d, const std::optional<std::string>& track, Problems& out) {
    Tick lastEnd = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.duration > 0) lastEnd = std::max(lastEnd, n.start + n.duration);
    const int bars = lastEnd > 0 ? int((lastEnd - 1) / kBar) + 1 : 0;
    Json span = Json::array();
    if (bars >= 1) {
        span.push(1);
        span.push(bars);
    }
    if (!(d["span"] == span)) out.push_back("span: " + d["span"].dump());
    std::vector<Pair> want;
    for (const auto& p : alignmentPairs(c, bars))
        if (!track || name(c, p.lead) == *track) want.push_back(p);
    const Json& got = d["pairs"];
    double sum = 0;
    if (!got.isArray() || got.size() != want.size()) {
        out.push_back("pairs: " + std::to_string(got.isArray() ? got.size() : 0) + " listed, expected " + std::to_string(want.size()));
        return;
    }
    for (std::size_t k = 0; k < want.size(); ++k) {
        const Json& g = got.asArray()[k];
        const auto& w = want[k];
        const double share = g["share"].asDouble(-9), ref = g["reference"].asDouble(-9), ex = g["excess"].asDouble(-9);
        if (g["lead"].asString() != name(c, w.lead) || g["other"].asString() != name(c, w.other) || !near(share, w.share, 1e-9) ||
            !near(ref, w.reference, 1e-9) || !near(ex, share - ref, 1e-12))
            out.push_back("pairs: entry " + std::to_string(k) + " " + g.dump() + " differs (expected share " + std::to_string(w.share) + ", reference " +
                          std::to_string(w.reference) + ", excess = share - reference)");
        sum += ex;
    }
    if (track) {
        if (d["track"].asString() != *track) out.push_back("track: " + d["track"].dump());
        if (want.empty() ? !d["track_mean"].isNull() : !near(d["track_mean"].asDouble(-9), sum / double(want.size()), 1e-12))
            out.push_back("track_mean: " + d["track_mean"].dump());
    } else {
        if (!d["track"].isNull() || !d["track_mean"].isNull()) out.push_back("track: set without --track");
        if (d["raw"].isNumber() && !near(d["raw"].asDouble(), sum / double(want.size()), 1e-9)) out.push_back("pairs: mean excess differs from raw");
    }
}

void gridProblems(const Composition& c, const Json& d, Problems& out) {
    std::size_t parts = 0;
    Tick lastOnset = -1, lastEnd = 0;
    for (const auto& t : c.tracks) {
        bool any = false;
        for (const auto& n : t.notes)
            if (n.duration > 0) {
                any = true;
                lastOnset = std::max(lastOnset, n.start);
                lastEnd = std::max(lastEnd, n.start + n.duration);
            }
        parts += any;
    }
    const int full = lastEnd > 0 ? int((lastEnd - 1) / kBar) + 1 : 0;
    if (d["full_bars"].asInt(-1) != full) out.push_back("full_bars: " + d["full_bars"].dump());
    if (parts < 2) {
        if (!d["sampled_bars"].isNull() || !d["coverage_share"].isNull()) out.push_back("sampled_bars: set although nothing was sampled");
        return;
    }
    const int sampled = int(lastOnset / kBar) + 1;
    if (d["sampled_bars"].asInt(-1) != sampled) out.push_back("sampled_bars: " + d["sampled_bars"].dump() + " expected " + std::to_string(sampled));
    if (d["sampled_slots"].asInt(-1) != std::int64_t(sampled) * (kBar / kSlot)) out.push_back("sampled_slots: " + d["sampled_slots"].dump());
    if (!near(d["coverage_share"].asDouble(-1), std::round(1000.0 * sampled / full) / 1000.0, 1e-12)) out.push_back("coverage_share: " + d["coverage_share"].dump());
}

Problems validate(const Composition& c, const Json& d, const std::optional<std::string>& track = std::nullopt) {
    Problems out;
    const std::string id = d["metric"].asString();
    std::vector<const char*> required = {"schema", "metric", "raw", "value", "unknown_reason"};
    if (id == "harmony.chord_tone_duration") required.insert(required.end(), {"tracks", "chord_source"});
    else if (id == "form.repeated_block_coverage")
        required.insert(required.end(), {"blocks", "covered_bars", "nonempty_bars", "compared_bars", "song_bars", "cap_reached", "compared"});
    else if (id == "texture.onset_alignment_excess") required.insert(required.end(), {"pairs", "span", "track", "track_mean"});
    else if (id == "groove.complementary_coverage") required.insert(required.end(), {"sampled_bars", "sampled_slots", "full_bars", "coverage_share"});
    else out.push_back("metric: unexpected id '" + id + "'");
    for (const char* k : required)
        if (!d.contains(k)) out.push_back(std::string(k) + ": missing");
    if (d["schema"].asString() != analysis::kMetricDetailsSchema) out.push_back("schema: " + d["schema"].dump());
    const auto all = analysis::computeAllMetrics(c);
    const MetricValue* v = registryValue(all, id);
    if (!v) out.push_back("metric: not in the registry values");
    else if (v->unknown) {
        if (!d["raw"].isNull() || !d["value"].isNull()) out.push_back("raw: should be null (the metric is unknown)");
        if (d["unknown_reason"].asString() + "" != v->explanation.substr(std::string("unknown: ").size())) out.push_back("unknown_reason: " + d["unknown_reason"].dump());
    } else {
        if (!d["raw"].isNumber() || d["raw"].asDouble() != v->raw) out.push_back("raw: " + d["raw"].dump() + " but analyze --all has " + Json(v->raw).dump());
        if (!d["value"].isNumber() || d["value"].asDouble() != v->value) out.push_back("value: " + d["value"].dump());
        if (!d["unknown_reason"].isNull()) out.push_back("unknown_reason: set for a known value");
    }
    if (id == "harmony.chord_tone_duration") harmonyProblems(c, d, out);
    if (id == "form.repeated_block_coverage") formProblems(c, d, out);
    if (id == "texture.onset_alignment_excess") alignmentProblems(c, d, track, out);
    if (id == "groove.complementary_coverage") gridProblems(c, d, out);
    return out;
}

bool hasProblem(const Problems& p, const std::string& field) {
    for (const auto& x : p)
        if (x.rfind(field + ":", 0) == 0) return true;
    return false;
}

std::optional<Json> details(const Composition& c, const std::string& id, const std::optional<std::string>& track = std::nullopt) {
    auto r = analysis::metricDetails(c, id, track);
    if (!r.ok()) {
        check(false, id + ": details refused " + r.error().code + ": " + r.error().message);
        return std::nullopt;
    }
    return r.value();
}

void expectValid(const Composition& c, const Json& d, const std::string& what, const std::optional<std::string>& track = std::nullopt) {
    for (const auto& p : validate(c, d, track)) check(false, what + ": " + p);
}

// An unknown result (Edge Cases): valid against the registry, null raw and value, the metric's own reason.
void expectUnknown(const Composition& c, const Json& d, const std::string& reason, const std::string& what) {
    expectValid(c, d, what);
    check(d["raw"].isNull() && d["value"].isNull(), what + ": raw and value null, got " + d["raw"].dump() + " / " + d["value"].dump());
    check(d["unknown_reason"].isString() && d["unknown_reason"].asString() == reason, what + ": reason '" + reason + "', got " + d["unknown_reason"].dump());
}

// ---------------- songs ----------------
Composition harmonySong() {
    Composition c;
    const std::vector<ChordEvent> chords = {chord(0, "C", 0, {0, 4, 7}),          chord(kBar, "F", 5, {5, 9, 0}),     chord(2 * kBar, "G", 7, {7, 11, 2}),
                                            chord(3 * kBar, "C", 0, {0, 4, 7}),   chord(4 * kBar, "Am", 9, {9, 0, 4}), chord(5 * kBar, "F", 5, {5, 9, 0}),
                                            chord(6 * kBar, "G", 7, {7, 11, 2}),  chord(7 * kBar, "C", 0, {0, 4, 7})};
    c.chords = chords;
    Track piano = track("Piano", TrackRole::Piano), bass = track("Bass", TrackRole::Bass), drums = track("Drums", TrackRole::Drums, kPercussionChannel);
    for (int b = 0; b < 8; ++b) {
        const auto& ch = chords[std::size_t(b)];
        const Tick s = b * kBar;
        // three chord tones and one non-chord tone (root + 2) per bar: chord-tone share 0.75
        piano.notes.push_back(note(s, 480, 60 + ch.root));
        piano.notes.push_back(note(s + 480, 480, 60 + ch.pitchClasses[1]));
        piano.notes.push_back(note(s + 960, 480, 60 + ch.pitchClasses[2]));
        piano.notes.push_back(note(s + 1440, 480, 62 + ch.root));
        bass.notes.push_back(note(s, 960, 36 + ch.root));
        bass.notes.push_back(note(s + 960, 960, 36 + ch.pitchClasses[2]));
        for (int q = 0; q < 4; ++q) drums.notes.push_back(note(s + q * 480, 120, 36));
    }
    c.tracks = {piano, bass, drums};
    return c;
}

// AABA, 8-bar sections: every A bar repeats exactly, all bars differ inside a section. Lead and Bass are pitched (bass
// only in A, the same note each bar), Drums play every bar, Shaker (percussion) only the last A.
Composition aabaSong() {
    Composition c;
    Track lead = track("Lead", TrackRole::Lead), bass = track("Bass", TrackRole::Bass), drums = track("Drums", TrackRole::Drums, kPercussionChannel),
          shaker = track("Shaker", TrackRole::Percussion, kPercussionChannel);
    for (int bar = 0; bar < 32; ++bar) {
        const int section = bar / 8, q = bar % 8;
        const bool a = section != 2;
        const Tick s = bar * kBar;
        lead.notes.push_back(note(s, 120, 60));
        lead.notes.push_back(note(s + (1 + q) * kSlot, 120, a ? 61 : 66));
        if (a) bass.notes.push_back(note(s, 240, 36));
        drums.notes.push_back(note(s, 120, 36));
        if (section == 3) shaker.notes.push_back(note(s + 960, 60, 70));
    }
    c.tracks = {lead, bass, drums, shaker};
    return c;
}

// Lead and drums in bar 1 only: one non-empty bar (form unknown), a song of one bar (alignment unknown).
Composition oneBarSong() {
    Composition c;
    Track lead = track("Lead", TrackRole::Lead), drums = track("Drums", TrackRole::Drums, kPercussionChannel);
    for (int q = 0; q < 4; ++q) {
        lead.notes.push_back(note(q * 480, 240, 60 + q));
        drums.notes.push_back(note(q * 480, 120, 36));
    }
    c.tracks = {lead, drums};
    return c;
}

// One part with notes over 4 bars and an empty second track (grid unknown).
Composition onePartSong() {
    Composition c;
    Track lead = track("Lead", TrackRole::Lead), bass = track("Bass", TrackRole::Bass);
    for (int bar = 0; bar < 4; ++bar) {
        lead.notes.push_back(note(bar * kBar, 480, 67));
        lead.notes.push_back(note(bar * kBar + 960, 480, 69));
    }
    c.tracks = {lead, bass};
    return c;
}

Composition longSong(int bars) {
    Composition c;
    Track lead = track("Lead", TrackRole::Lead), drums = track("Drums", TrackRole::Drums, kPercussionChannel);
    for (int bar = 0; bar < bars; ++bar) {
        lead.notes.push_back(note(bar * kBar, 240, 60 + bar % 5));
        lead.notes.push_back(note(bar * kBar + 960, 240, 64));
        drums.notes.push_back(note(bar * kBar, 120, 36));
    }
    c.tracks = {lead, drums};
    return c;
}

// 16 bars; the kick sits on beat 1 and on a sixteenth that changes every bar; the bass plays with the kick, the pad on the
// sixteenth the kick uses in the next bar (never with the drums of its own bar).
Composition alignmentSong() {
    Composition c;
    Track bass = track("Bass", TrackRole::Bass), drums = track("Drums", TrackRole::Drums, kPercussionChannel), pad = track("Pad", TrackRole::Pad);
    auto kickSlot = [](int bar) { return 1 + (bar * 5) % 15; };
    for (int bar = 0; bar < 16; ++bar) {
        const Tick s = bar * kBar;
        drums.notes.push_back(note(s, 60, 36));
        drums.notes.push_back(note(s + kickSlot(bar) * kSlot, 60, 36));
        bass.notes.push_back(note(s, 60, 36));
        bass.notes.push_back(note(s + kickSlot(bar) * kSlot, 60, 38));
        pad.notes.push_back(note(s + kickSlot(bar + 1) * kSlot, 60, 64));
    }
    c.tracks = {bass, drums, pad};
    return c;
}

// 32 bars; the last onset is in bar 30 (a note held to the end of bar 32).
Composition gridSong() {
    Composition c;
    Track lead = track("Lead", TrackRole::Lead), bass = track("Bass", TrackRole::Bass);
    for (int bar = 0; bar < 29; ++bar) {
        lead.notes.push_back(note(bar * kBar, 480, 67));
        lead.notes.push_back(note(bar * kBar + 960, 480, 69));
        bass.notes.push_back(note(bar * kBar + 480, 480, 40));
    }
    bass.notes.push_back(note(29 * kBar, 3 * kBar, 43));
    c.tracks = {lead, bass};
    return c;
}

// 200 bars, 16 tracks (one drum track), four notes a bar each, a chord every bar.
Composition bigSong() {
    Composition c;
    for (int i = 0; i < 16; ++i) {
        Track t = i == 0 ? track("Drums", TrackRole::Drums, kPercussionChannel) : track("Part " + std::to_string(i), i == 1 ? TrackRole::Bass : TrackRole::Other, i);
        for (int bar = 0; bar < 200; ++bar)
            for (int q = 0; q < 4; ++q)
                t.notes.push_back(note(bar * kBar + q * 480 + ((bar + i + q) % 3) * kSlot, 240, 40 + (i * 3 + bar + q * 4) % 40));
        c.tracks.push_back(t);
    }
    for (int bar = 0; bar < 200; ++bar) c.chords.push_back(chord(bar * kBar, bar % 2 ? "F" : "C", bar % 2 ? 5 : 0, bar % 2 ? std::vector<int>{5, 9, 0} : std::vector<int>{0, 4, 7}));
    return c;
}

Json range(int first, int last) {
    Json r = Json::array();
    r.push(first);
    r.push(last);
    return r;
}

std::vector<std::string> strings(const Json& list, const char* key) {
    std::vector<std::string> out;
    if (list.isArray())
        for (const auto& x : list.asArray()) out.push_back(key ? x[key].asString() : x.asString());
    return out;
}

// ---------------- modes ----------------
void harmonyMode() {
    const Composition c = harmonySong();
    if (const auto d = details(c, "harmony.chord_tone_duration")) {
        expectValid(c, *d, "harmony");
        check(strings((*d)["tracks"], "name") == std::vector<std::string>{"Piano", "Bass"}, "harmony: contributing tracks are Piano and Bass (drums have no pitch)");
        check(strings((*d)["tracks"], "role") == std::vector<std::string>{roleName(TrackRole::Piano), roleName(TrackRole::Bass)}, "harmony: roles of Piano and Bass");
        check((*d)["chord_source"]["kind"].asString() == "song chord events" && (*d)["chord_source"]["count"].asInt() == 8, "harmony: song chord events: 8");
        check((*d)["raw"].asDouble() == 0.875, "harmony: raw 0.875 (piano 3 of 4 quarters on chord tones, bass all)");
    }
    Composition none = c;
    none.chords.clear();
    if (const auto d = details(none, "harmony.chord_tone_duration")) {
        expectValid(none, *d, "harmony without chords");
        check((*d)["chord_source"]["kind"].asString() == "none" && (*d)["raw"].isNull() && (*d)["unknown_reason"].asString() == "no chord map",
              "harmony without chords: source none, value unknown (no chord map)");
    }
}

void formMode() {
    const Composition c = aabaSong();
    if (const auto d = details(c, "form.repeated_block_coverage")) {
        expectValid(c, *d, "form AABA");
        std::vector<std::string> runs;
        for (const auto& b : (*d)["blocks"].asArray())
            runs.push_back(std::to_string(b["statement_start_bar"].asInt()) + "->" + std::to_string(b["repeat_start_bar"].asInt()) + "x" +
                           std::to_string(b["length_bars"].asInt()));
        check(runs == std::vector<std::string>{"1->9x8", "9->25x8", "1->25x8"}, "form AABA: the three A runs 1->9, 9->25, 1->25 of 8 bars");
        const auto& last = (*d)["blocks"].asArray().back();
        check(strings(last["tracks_statement"], nullptr) == std::vector<std::string>{"Lead", "Bass", "Drums"} &&
                  strings(last["tracks_repeat"], nullptr) == std::vector<std::string>{"Lead", "Bass", "Drums", "Shaker"},
              "form AABA: the shaker sounds only in the last A");
        check((*d)["covered_bars"].asInt() == 24 && (*d)["nonempty_bars"].asInt() == 32 && (*d)["raw"].asDouble() == 0.75, "form AABA: 24 of 32 bars covered = raw 0.75");
        check(!(*d)["cap_reached"].asBool(), "form AABA: cap not reached");
    }
    const Composition longer = longSong(300);
    if (const auto d = details(longer, "form.repeated_block_coverage")) {
        expectValid(longer, *d, "form 300 bars");
        check((*d)["cap_reached"].asBool() && (*d)["compared"] == range(1, 256) && (*d)["song_bars"].asInt() == 300, "form 300 bars: cap reached, compared [1, 256]");
    }
    const Composition one = oneBarSong();
    if (const auto d = details(one, "form.repeated_block_coverage")) {
        expectUnknown(one, *d, "fewer than two non-empty bars", "form one bar");
        check((*d)["blocks"].isArray() && (*d)["blocks"].size() == 0 && (*d)["covered_bars"].asInt(-1) == 0 && (*d)["nonempty_bars"].asInt(-1) == 1,
              "form one bar: no block, 0 covered of 1 non-empty bar, got " + d->dump());
    }
}

void alignmentMode() {
    const Composition c = alignmentSong();
    if (const auto d = details(c, "texture.onset_alignment_excess")) {
        expectValid(c, *d, "alignment");
        check((*d)["span"] == range(1, 16), "alignment: span [1, 16]");
        double bassDrums = 0, padDrums = 0;
        for (const auto& p : (*d)["pairs"].asArray()) {
            if (p["lead"].asString() == "Bass" && p["other"].asString() == "Drums") bassDrums = p["excess"].asDouble();
            if (p["lead"].asString() == "Pad" && p["other"].asString() == "Drums") padDrums = p["excess"].asDouble();
        }
        check(bassDrums > 0.1, "alignment: (Bass, Drums) excess positive, got " + std::to_string(bassDrums));
        check(padDrums < -0.1, "alignment: (Pad, Drums) excess negative, got " + std::to_string(padDrums));
        check((*d)["pairs"].size() == 4, "alignment: four ordered pairs (Bass and Pad lead)");
    }
    if (const auto d = details(c, "texture.onset_alignment_excess", std::string("Bass"))) {
        expectValid(c, *d, "alignment --track Bass", std::string("Bass"));
        bool onlyBass = (*d)["pairs"].size() == 2;
        for (const auto& p : (*d)["pairs"].asArray()) onlyBass = onlyBass && p["lead"].asString() == "Bass";
        check(onlyBass && (*d)["track"].asString() == "Bass" && (*d)["track_mean"].isNumber(), "alignment --track Bass: only the two Bass-led pairs and their mean");
    }
    auto unknown = analysis::metricDetails(c, "texture.onset_alignment_excess", std::string("Cello"));
    check(!unknown.ok() && unknown.error().code == "analysis.details.track" && unknown.error().message.find("Bass, Drums, Pad") != std::string::npos,
          "alignment: an unknown track is refused with the track names");
    auto misplaced = analysis::metricDetails(c, "harmony.chord_tone_duration", std::string("Bass"));
    check(!misplaced.ok() && misplaced.error().code == "analysis.details.track", "a track for another metric is refused");
    auto other = analysis::metricDetails(c, "harmony.chord_tone_ratio");
    check(!other.ok() && other.error().code == "analysis.details.unknown_metric" && other.error().message.find("groove.complementary_coverage") != std::string::npos,
          "an id without details is refused, listing the four ids");
    const Composition one = oneBarSong();
    if (const auto d = details(one, "texture.onset_alignment_excess")) {
        expectUnknown(one, *d, "song shorter than 2 bars", "alignment one bar");
        check((*d)["pairs"].isArray() && (*d)["pairs"].size() == 0 && (*d)["track_mean"].isNull() && (*d)["span"] == range(1, 1),
              "alignment one bar: no pair, no mean, span [1, 1], got " + d->dump());
    }
}

void gridMode() {
    const Composition c = gridSong();
    if (const auto d = details(c, "groove.complementary_coverage")) {
        expectValid(c, *d, "grid");
        check((*d)["sampled_bars"].asInt() == 30 && (*d)["full_bars"].asInt() == 32 && (*d)["sampled_slots"].asInt() == 480 && (*d)["coverage_share"].asDouble() == 0.938,
              "grid: sampled 30 of 32 bars (480 slots), share 0.938, got " + d->dump());
    }
    const Composition one = onePartSong();
    if (const auto d = details(one, "groove.complementary_coverage")) {
        expectUnknown(one, *d, "fewer than two parts with notes", "grid one part");
        check((*d)["sampled_bars"].isNull() && (*d)["sampled_slots"].isNull() && (*d)["coverage_share"].isNull() && (*d)["full_bars"].asInt(-1) == 4,
              "grid one part: sampled bars, slots and share null, full_bars 4, got " + d->dump());
    }
}

int plantedMode() {
    struct Case { const char* what; const char* field; Composition song; std::string id; void (*mutate)(Json&); };
    const Composition harmony = harmonySong();
    std::vector<Case> cases = {
        {"raw changed", "raw", harmony, "harmony.chord_tone_duration", [](Json& j) { j["raw"] = j["raw"].asDouble() + 0.01; }},
        {"a contributing track dropped", "tracks", harmony, "harmony.chord_tone_duration",
         [](Json& j) {
             JsonArray t = j["tracks"].asArray();
             t.erase(t.begin() + 1);
             j["tracks"] = Json(t);
         }},
        {"cap_reached cleared on the 300-bar song", "cap_reached", longSong(300), "form.repeated_block_coverage", [](Json& j) { j["cap_reached"] = false; }},
        {"one pair's sign flipped", "pairs", alignmentSong(), "texture.onset_alignment_excess",
         [](Json& j) {
             JsonArray p = j["pairs"].asArray();
             p[0]["excess"] = -p[0]["excess"].asDouble();
             j["pairs"] = Json(p);
         }},
        {"coverage share changed", "coverage_share", gridSong(), "groove.complementary_coverage", [](Json& j) { j["coverage_share"] = 1.0; }},
        {"a required field omitted", "chord_source", harmony, "harmony.chord_tone_duration", [](Json& j) { j.mutObject().erase("chord_source"); }},
    };
    int rejected = 0;
    for (auto& k : cases) {
        const auto d = details(k.song, k.id);
        if (!d) continue;
        Json m = *d;
        k.mutate(m);
        const Problems p = validate(k.song, m);
        if (hasProblem(p, k.field)) ++rejected;
        else check(false, std::string("planted: ") + k.what + " was not rejected for " + k.field);
    }
    // a forced mismatch against the registry value is a parity refusal
    if (const auto d = details(harmony, "harmony.chord_tone_duration")) {
        MetricValue forced = *registryValue(analysis::computeAllMetrics(harmony), "harmony.chord_tone_duration");
        check(analysis::checkMetricDetailsParity(*d, forced).ok(), "parity: the real details pass the guard");
        forced.raw += 0.5;
        auto refused = analysis::checkMetricDetailsParity(*d, forced);
        check(!refused.ok() && refused.error().code == "analysis.details.parity", "parity: a forced raw mismatch gives analysis.details.parity");
        forced = *registryValue(analysis::computeAllMetrics(harmony), "harmony.chord_tone_duration");
        forced.unknown = true;
        refused = analysis::checkMetricDetailsParity(*d, forced);
        check(!refused.ok() && refused.error().code == "analysis.details.parity", "parity: a forced unknown mismatch gives analysis.details.parity");
    }
    // SC-003: each detail of a 200-bar, 16-track song under 1 s (best of three runs, the parity guard included)
    const Composition big = bigSong();
    for (const auto& id : analysis::detailedMetricIds()) {
        double best = 1e9;
        for (int run = 0; run < 3; ++run) {
            const auto t0 = std::chrono::steady_clock::now();
            auto r = analysis::metricDetails(big, id);
            const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            check(r.ok(), id + " on the 200-bar song: " + (r.ok() ? std::string() : r.error().code));
            best = std::min(best, s);
        }
        check(best < 1.0, id + " on the 200-bar, 16-track song took " + std::to_string(best) + " s (limit 1 s)");
    }
    return rejected;
}

}  // namespace

MG_TEST_MAIN_ARGS(metric_details_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int rejected = 0;
    if (mode == "harmony") harmonyMode();
    else if (mode == "form") formMode();
    else if (mode == "alignment") alignmentMode();
    else if (mode == "grid") gridMode();
    else if (mode == "planted") rejected = plantedMode();
    else {
        std::printf("usage: metric_details_check <harmony|form|alignment|grid|planted>\n");
        return 2;
    }
    if (failures) {
        std::printf("metric_details_check: %d failure(s) (%s)\n", failures, mode.c_str());
        return 1;
    }
    if (mode == "planted") std::printf("metric_details_check: OK planted (%d rejected)\n", rejected);
    else std::printf("metric_details_check: OK (%s)\n", mode.c_str());
    return 0;
}
