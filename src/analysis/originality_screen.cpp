// MG-669 (R6-008): product report over the shipped MG-085 near-literal screen (see originality_screen.h). The engine's
// screenOriginality and ReferenceCorpus are used unchanged; this file keeps the source table (label, provenance,
// identity, lines) beside the corpus so no label is discarded, and maps every engine match back to it.
#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/analysis/detector_comparison.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <map>
#include <set>
#include <string_view>
#include <tuple>
#include <unordered_map>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/motif_search.h"
#include "midigenesis/analysis/originality_error_rates.h"
#include "midigenesis/analysis/originality_spans.h"
#include "midigenesis/analysis/similarity_representations.h"
#include "midigenesis/core/project.h"

namespace mg::analysis {

namespace {

double sixPlaces(double x) { return std::floor(x * 1e6 + 0.5) / 1e6; }

bool pitchedTrack(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

std::vector<Note> topLine(const std::vector<Note>& notes) {
    std::map<Tick, Note> top;
    for (const auto& n : notes) {
        auto it = top.find(n.start);
        if (it == top.end() || n.pitch > it->second.pitch) top[n.start] = n;
    }
    std::vector<Note> line;
    line.reserve(top.size());
    for (auto& [k, n] : top) line.push_back(n);
    return line;
}

std::size_t ngramCount(const std::vector<Note>& melody) { return fingerprint(melody, kScreenNgram).grams.size(); }

Json lineJson(const std::string& track, const std::vector<Note>& melody) {
    Json l = Json::object();
    l["track"] = track;
    l["notes"] = static_cast<std::int64_t>(melody.size());
    l["ngrams"] = static_cast<std::int64_t>(ngramCount(melody));
    return l;
}

Json detectorJson() {
    Json d = Json::object();
    d["name"] = kScreenDetectorName;
    d["version"] = kScreenDetectorVersion;
    d["n"] = kScreenNgram;
    d["unit"] = "the top line (highest note per onset) of each pitched track; drum and percussion tracks are not screened";
    d["symbols"] = "pitch interval clamped to +/-12 semitones and duration-ratio class of consecutive notes";
    d["transposition"] = "invariant";
    d["transposition_rule"] =
        "Pitch intervals and duration ratios are compared, never absolute pitches, so a copy transposed by any interval "
        "gives the same overlap and is reported as a hit when the original is.";
    return d;
}

// MG-1241: the reference song the all_voice and combined modes screen: the source's song when known, else one track per line.
Composition referenceSong(const ScreenSource& s) {
    if (s.score) return *s.score;
    Composition c;
    c.timeMap = TimeMap(screenReferencePpq(s));
    for (const auto& l : s.lines) {
        Track t;
        t.name = l.track;
        t.role = TrackRole::Lead;
        t.notes = l.melody;
        c.tracks.push_back(std::move(t));
    }
    return c;
}

const char* rhythmOf(SimRepr r) { return r == SimRepr::Interval ? "sensitive" : "invariant"; }

// MG-1243: exact steps on a 480-per-quarter grid and the longest run two lines share exactly.
constexpr int kGridPpq = 480;

Tick toGrid(Tick t, int ppq) {
    if (ppq <= 0 || ppq == kGridPpq) return t;
    return static_cast<Tick>(std::floor(static_cast<double>(t) * kGridPpq / ppq + 0.5));
}

using Step = std::tuple<int, Tick, Tick, Tick>;  // pitch interval, onset distance, previous length, length

std::vector<Step> stepsOf(const std::vector<Note>& line, int ppq) {
    std::vector<Step> out;
    for (std::size_t i = 1; i < line.size(); ++i)
        out.emplace_back(line[i].pitch - line[i - 1].pitch, toGrid(line[i].start, ppq) - toGrid(line[i - 1].start, ppq),
                         toGrid(line[i - 1].duration, ppq), toGrid(line[i].duration, ppq));
    return out;
}

struct ExactRun {
    int notes = 0;      // 0 when no step is shared
    double beats = 0.0;  // on the reference line, first onset to last end, in quarters
    std::size_t songFirst = 0, refFirst = 0;  // index of the first note of the run in each line
    std::size_t songLine = 0;                 // MG-1244: index of the song line in screenLinesOf(candidate)
    bool hit() const { return notes >= kScreenRunMinNotes && beats >= kScreenRunMinBeats; }
};

// Longest common run of equal consecutive steps; ties keep the earliest song position, then the earliest reference one.
ExactRun longestExactRun(const std::vector<Note>& song, int songPpq, const std::vector<Note>& ref, int refPpq) {
    const auto a = stepsOf(song, songPpq), b = stepsOf(ref, refPpq);
    ExactRun best;
    std::size_t bestLen = 0, bestEndA = 0, bestEndB = 0;
    std::vector<std::size_t> prev(b.size() + 1, 0), cur(b.size() + 1, 0);
    for (std::size_t i = 1; i <= a.size(); ++i) {
        for (std::size_t j = 1; j <= b.size(); ++j) {
            cur[j] = a[i - 1] == b[j - 1] ? prev[j - 1] + 1 : 0;
            if (cur[j] > bestLen) bestLen = cur[j], bestEndA = i, bestEndB = j;
        }
        std::swap(prev, cur);
    }
    if (bestLen == 0) return best;
    best.notes = static_cast<int>(bestLen + 1);
    best.songFirst = bestEndA - bestLen;
    best.refFirst = bestEndB - bestLen;
    const Note& first = ref[best.refFirst];
    const Note& last = ref[best.refFirst + bestLen];
    const Tick span = toGrid(last.start, refPpq) + toGrid(last.duration, refPpq) - toGrid(first.start, refPpq);
    best.beats = sixPlaces(static_cast<double>(span) / kGridPpq);
    return best;
}

// MG-5009: which rules of the top line can run on one song. A pair was compared when one rule fits both sides; without that not even
// the song against itself would be found, so "clear" would be false. The steps and shapes of the all_voice mode need as many notes
// or more, and equal rhythm alone is no comparison of a tune.
struct TopReach {
    bool pitched = false;  // a pitched track with notes
    bool ngrams = false;   // a line with at least one n-gram
    bool run = false;      // a line of kScreenRunMinNotes notes over kScreenRunMinBeats beats
    bool any() const { return ngrams || run; }
};

TopReach topReach(const std::vector<ScreenLine>& lines, int ppq) {
    TopReach r;
    for (const auto& l : lines) {
        if (l.melody.empty()) continue;
        r.pitched = true;
        if (ngramCount(l.melody) > 0) r.ngrams = true;
        Tick end = 0;  // the latest end: a run can end on an earlier note that sounds longer than the last one
        for (const Note& n : l.melody) end = std::max(end, toGrid(n.start, ppq) + toGrid(n.duration, ppq));
        const Tick span = end - toGrid(l.melody.front().start, ppq);
        if (l.melody.size() >= static_cast<std::size_t>(kScreenRunMinNotes) && span >= static_cast<Tick>(kScreenRunMinBeats) * kGridPpq) r.run = true;
    }
    return r;
}

// The reason why a pair was not compared, with its sentence. `song` is "the song", or "the chosen part of the song" when only some bars
// or tracks were screened. The minimum says what the mode needs; the combined mode asks no length of the song.
Json leftOutJson(const std::string& source, const std::string& reason, const std::string& song, bool combined) {
    const auto n = [](int x) { return std::to_string(x); };
    const std::string pitches = " with " + n(kSpanMinPitches) + " different pitches";
    const std::string top = n(kScreenNgram + 1) + " notes, or " + n(kScreenRunMinNotes) + " notes over " + n(kScreenRunMinBeats) + " beats";
    const std::string forSong = combined ? n(kSpanMinNotes) + " notes" + pitches : top;
    const std::string forReference = combined ? n(kSpanMinNotes) + " notes over " + n(kSpanMinBeats) + " beats" + pitches : top;
    std::string text;
    if (reason == "song_no_pitched_notes") text = song + " has no pitched notes to compare";
    else if (reason == "reference_no_pitched_notes") text = "the reference has no pitched notes to compare";
    else if (reason == "song_too_short") text = "no line of " + song + " reaches the minimum of this mode (" + forSong + ")";
    else if (reason == "reference_too_short") text = "no line of the reference reaches the minimum of this mode (" + forReference + ")";
    else text = "no rule of this mode fits both " + song + " and the reference (" + top + ")";
    return JsonObject{{"source", source}, {"reason", reason}, {"text", text}};
}

const char* ppqSource(const ScreenSource& s) {
    if (s.score && !s.notesGiven) return "song";
    return s.ppq ? "stated" : "assumed";
}

// MG-1244: where a run lies in one song: track, first onset, end of the last note and the 1-based bars it covers.
Json spanJson(const std::string& track, const std::vector<Note>& line, std::size_t first, int notes, const TimeMap& tm) {
    const Note& a = line[first];
    const Note& b = line[first + static_cast<std::size_t>(notes) - 1];
    const Tick start = a.start, end = std::max(b.start + b.duration, a.start + 1);
    Json j = Json::object();
    j["track"] = track;
    j["start_tick"] = static_cast<std::int64_t>(start);
    j["end_tick"] = static_cast<std::int64_t>(end);
    Json bars = Json::array();
    bars.push(static_cast<std::int64_t>(tm.tickToBar(start).bar + 1));
    bars.push(static_cast<std::int64_t>(tm.tickToBar(end - 1).bar + 1));
    j["bars"] = std::move(bars);
    return j;
}


// MG-2633: one located voice run between a song voice line and a reference voice line.
struct VoiceLoc {
    std::size_t source = 0;
    std::string songTrack, songVoice, refTrack, refVoice;
    const std::vector<Note>* songLine = nullptr;
    const std::vector<Note>* refLine = nullptr;
    std::size_t songFirst = 0, refFirst = 0;
    int notes = 0;
};

struct NamedLine {
    std::string track, voice;
    std::vector<Note> notes;
};

std::vector<NamedLine> namedVoiceLines(const Composition& c) {
    std::vector<NamedLine> out;
    for (const auto& t : c.tracks) {
        if (!pitchedTrack(t) || t.notes.empty()) continue;
        for (auto& v : voiceLines(t)) out.push_back({t.name, v.label, std::move(v.notes)});
    }
    return out;
}

// The longest exact run of consecutive pitch intervals (transposition invariant, rhythm ignored) shared by two lines,
// at least kScreenRunMinNotes notes; the earliest song position on ties. notes = 0 when there is none.
VoiceLoc longestIntervalRun(const std::vector<Note>& song, const std::vector<Note>& ref) {
    VoiceLoc best;
    const std::size_t k = static_cast<std::size_t>(kScreenRunMinNotes) - 1;  // intervals in a minimum run
    if (song.size() <= k || ref.size() <= k) return best;
    auto iv = [](const std::vector<Note>& l, std::size_t i) { return l[i + 1].pitch - l[i].pitch; };
    auto key = [&](const std::vector<Note>& l, std::size_t i) {
        std::string s;
        for (std::size_t j = i; j < i + k; ++j) s += std::to_string(iv(l, j)) + ",";
        return s;
    };
    std::unordered_map<std::string, std::vector<std::size_t>> index;
    for (std::size_t i = 0; i + k < ref.size(); ++i) index[key(ref, i)].push_back(i);
    for (std::size_t i = 0; i + k < song.size(); ++i) {
        auto hit = index.find(key(song, i));
        if (hit == index.end()) continue;
        for (std::size_t r : hit->second) {
            std::size_t len = k;  // intervals matched
            while (i + len + 1 < song.size() && r + len + 1 < ref.size() && iv(song, i + len) == iv(ref, r + len)) ++len;
            const int notes = static_cast<int>(len + 1);
            if (notes > best.notes) {
                best.notes = notes;
                best.songFirst = i;
                best.refFirst = r;
            }
        }
    }
    return best;
}

// ---------------- MG-3382: one statement per reference ----------------

std::string plainNumber(double v) {
    std::string s = Json(v).dump();
    if (s.ends_with(".0")) s.resize(s.size() - 2);
    return s;
}

std::string localStatement(const char* status, const ReferenceSpans& s) {
    if (std::string_view(status) == "no_local_match") return "no local match";
    if (s.places == 0) return "global overlap at or over the threshold, no passage reaches the minimum span";
    const std::string equal = s.longest["notes_equal"].dump();
    const std::int64_t changed = s.longest["notes_changed"].asInt();
    std::string out = std::string_view(status) == "global_and_local" ? "global overlap at or over the threshold and a local match: longest "
                                                                      : "local match under the global threshold: longest ";
    out += changed == 0 ? equal + " notes" : equal + " equal notes with " + std::to_string(changed) + " changed between them";
    out += " (" + plainNumber(s.longest["beats"].asDouble()) + " beats) in " + std::to_string(s.places) + (s.places == 1 ? " place, " : " places, ");
    return out + std::to_string(s.equalNotes) + " notes in all";
}

// `global`: the largest overlap of the reference's match rows, none when it has no row.
Json localSummaryEntry(const std::string& label, std::optional<double> global, const Json& threshold, const ReferenceSpans& s) {
    const bool over = global.value_or(0.0) >= threshold["value"].asDouble();
    const bool local = s.places > 0;
    const char* status = over ? (local ? "global_and_local" : "global_only") : (local ? "local_under_global" : "no_local_match");
    Json e = Json::object();
    e["source"] = label;
    Json g = Json::object();
    g["value"] = global.value_or(0.0);
    if (!global) g["note"] = "no top-line rows";
    g["threshold"] = threshold["value"];
    g["threshold_status"] = threshold["status"];
    e["global"] = std::move(g);
    e["status"] = status;
    if (local) e["maximum_run"] = s.longest;
    e["places"] = static_cast<std::int64_t>(s.places);
    e["total_equal_notes"] = s.equalNotes;
    e["places_listed"] = s.listed;
    e["places_dropped"] = static_cast<std::int64_t>(s.places - s.listed.size());
    e["statement"] = localStatement(status, s);
    return e;
}

// ---------------- MG-3383: common pattern or near copy ----------------

constexpr int kCommonPieces = 2;         // a sequence is common when this many background pieces hold it
constexpr double kCommonShare = 0.8;     // of a row's shared sequences
constexpr std::size_t kMaxCommonSources = 8;
constexpr const char* kCommonRule =
    "common = held by at least 2 background pieces; common_pattern when at least 0.8 of the shared sequences are common; "
    "describes the declared background only, never a legal or merit judgement; hits are unchanged; the numbers 2 and 0.8 are "
    "not calibrated";

struct BackgroundPiece {
    std::string label;
    std::set<std::uint64_t> grams;
};

Json classificationJson(bool hit, const std::vector<std::uint64_t>& shared, const std::vector<BackgroundPiece>& background) {
    std::vector<std::pair<std::string, std::int64_t>> holders;  // label, shared sequences held
    for (const auto& b : background) {
        const auto held = std::count_if(shared.begin(), shared.end(), [&](std::uint64_t g) { return b.grams.count(g) > 0; });
        if (held > 0) holders.push_back({b.label, held});
    }
    std::sort(holders.begin(), holders.end(), [](const auto& a, const auto& b) { return std::tie(b.second, a.first) < std::tie(a.second, b.first); });
    const auto common = std::count_if(shared.begin(), shared.end(), [&](std::uint64_t g) {
        return std::count_if(background.begin(), background.end(), [&](const BackgroundPiece& b) { return b.grams.count(g) > 0; }) >= kCommonPieces;
    });
    const double share = shared.empty() ? 0.0 : static_cast<double>(common) / static_cast<double>(shared.size());
    Json c = Json::object();
    c["label"] = !hit ? "no_hit" : share >= kCommonShare ? "common_pattern" : "near_copy";
    c["common_share"] = sixPlaces(share);
    if (!hit) holders.clear();
    Json sources = Json::array();
    for (std::size_t i = 0; i < holders.size() && i < kMaxCommonSources; ++i) {
        Json e = Json::object();
        e["label"] = holders[i].first;
        e["sequences"] = holders[i].second;
        sources.push(std::move(e));
    }
    c["sources_dropped"] = static_cast<std::int64_t>(holders.size() - sources.size());
    c["sources"] = std::move(sources);
    c["rule"] = kCommonRule;
    return c;
}
}  // namespace

// MG-3807: a stated version or approver: one line of at most 128 bytes ("" = not stated).
int screenReferencePpq(const ScreenSource& s) { return s.score ? s.score->timeMap.ppq() : s.ppq.value_or(kGridPpq); }

static bool oneShortLine(const std::string& s) {
    return s.size() <= 128 && std::none_of(s.begin(), s.end(), [](unsigned char c) { return c < 0x20 || c == 0x7f; });
}

// The version of a reference that states none: the sha256 of the pitches, starts and lengths the screen compares.
static std::string contentVersion(const ScreenSource& s) {
    std::string text;
    for (const auto& l : s.lines) {
        text += "line\n";
        for (const auto& n : l.melody)
            text += std::to_string(n.pitch) + " " + std::to_string(n.start) + " " + std::to_string(n.duration) + "\n";
    }
    return "sha256:" + sha256Hex(text);
}

static void writeApproval(const ScreenSource& s, Json& e) {
    const bool ownWork = s.provenance == "original";
    e["version"] = s.version.empty() ? contentVersion(s) : s.version;
    e["version_source"] = s.version.empty() ? "content" : "stated";
    e["approval"] = ownWork ? "own_work" : "approved";
    e["approved_by"] = !s.approvedBy.empty() ? s.approvedBy : ownWork ? "not needed: own work" : "not named";
}

const char* screenModeName(ScreenMode m) {
    return m == ScreenMode::AllVoice ? "all_voice" : m == ScreenMode::Combined ? "combined" : "top";
}

std::optional<ScreenMode> screenModeFromName(std::string_view name) {
    if (name == "top") return ScreenMode::Top;
    if (name == "all_voice") return ScreenMode::AllVoice;
    if (name == "combined") return ScreenMode::Combined;
    return std::nullopt;
}

std::vector<ScreenLine> screenLinesOf(const Composition& c) {
    std::vector<ScreenLine> out;
    for (const auto& t : c.tracks) {
        if (!pitchedTrack(t) || t.notes.empty()) continue;
        out.push_back({t.name, topLine(t.notes)});
    }
    return out;
}

Result<Json> originalityScreenJson(const Composition& candidate, const std::vector<ScreenSource>& sources, double threshold,
                                   bool callerThreshold) {
    return originalityScreenJson(candidate, sources, threshold, callerThreshold, ScreenOptions{});
}

// The report of candidate (already restricted to the named tracks, MG-2304) against the sources.
static Result<Json> screenReport(const Composition& candidate, const std::vector<ScreenSource>& sources, double threshold,
                                 bool callerThreshold, const ScreenOptions& options, bool part) {
    if (!(threshold > 0.0 && threshold <= 1.0)) return Result<Json>::fail("screen.threshold", "the threshold must be greater than 0 and at most 1");
    if (sources.size() > kMaxScreenSources)
        return Result<Json>::fail("screen.sources", "at most " + std::to_string(kMaxScreenSources) + " reference sources");
    std::set<std::string> labels;
    for (const auto& s : sources) {
        if (s.label.empty() || s.label.size() > kMaxScreenLabelBytes)
            return Result<Json>::fail("screen.label", "a source label must have 1 to " + std::to_string(kMaxScreenLabelBytes) + " bytes");
        if (!labels.insert(s.label).second) return Result<Json>::fail("screen.label", "duplicate source label '" + s.label + "'");
        if (!oneShortLine(s.version) || !oneShortLine(s.approvedBy))
            return Result<Json>::fail("screen.reference_record", "source '" + s.label + "': the version and the approver must be one line of at most 128 bytes");
        if (s.ppq && (*s.ppq < 1 || *s.ppq > 32767))
            return Result<Json>::fail("screen.ppq", "source '" + s.label + "': ppq must be 1 to 32767");
        if (s.ppq && s.score && *s.ppq != s.score->timeMap.ppq())
            return Result<Json>::fail("screen.ppq", "source '" + s.label + "': ppq " + std::to_string(*s.ppq) + " differs from the " +
                                                        std::to_string(s.score->timeMap.ppq()) + " of its song");
    }

    // MG-1242: background corpus checks (labels unique within the background) and document frequencies.
    if (options.background.size() > kMaxScreenSources)
        return Result<Json>::fail("screen.background", "at most " + std::to_string(kMaxScreenSources) + " background pieces");
    std::set<std::string> bgLabels;
    std::map<std::uint64_t, int> docFreq;
    std::vector<BackgroundPiece> backgroundPieces;  // MG-3383
    for (const auto& b : options.background) {
        if (b.label.empty() || b.label.size() > kMaxScreenLabelBytes)
            return Result<Json>::fail("screen.label", "a background label must have 1 to " + std::to_string(kMaxScreenLabelBytes) + " bytes");
        if (!bgLabels.insert(b.label).second) return Result<Json>::fail("screen.label", "duplicate background label '" + b.label + "'");
        ReferenceCorpus probe;
        if (auto st = probe.add("probe", b.provenance, {}); !st.ok())
            return Result<Json>::fail("screen.provenance", "background '" + b.label + "': " + st.error().message);
        std::set<std::uint64_t> grams;
        for (const auto& l : b.lines)
            for (auto g : fingerprint(l.melody, kScreenNgram).grams) grams.insert(g);
        for (auto g : grams) ++docFreq[g];
        backgroundPieces.push_back({b.label, std::move(grams)});
    }
    const bool weighted = !options.background.empty();
    const double pieces = static_cast<double>(options.background.size());
    auto weightOf = [&](std::uint64_t g) {
        auto it = docFreq.find(g);
        const double df = it == docFreq.end() ? 0.0 : static_cast<double>(it->second);
        return 1.0 + std::log((pieces + 1.0) / (df + 1.0));
    };
    std::map<std::string, std::vector<std::uint64_t>> candidateGrams;  // first line of each track name
    for (const auto& l : screenLinesOf(candidate))
        if (!candidateGrams.count(l.track)) candidateGrams[l.track] = fingerprint(l.melody, kScreenNgram).grams;

    // Engine corpus: one entry per source line, keyed "<source index>/<line index>"; the corpus applies the shipped
    // provenance rule (original or approved:...) and keeps fingerprints only, so the table below keeps the labels.
    ReferenceCorpus corpus;
    std::map<std::string, std::pair<std::size_t, std::size_t>> keyOf;
    for (std::size_t i = 0; i < sources.size(); ++i) {
        const auto& s = sources[i];
        if (s.lines.empty()) {
            // An empty source still has its provenance checked.
            ReferenceCorpus probe;
            if (auto st = probe.add("probe", s.provenance, {}); !st.ok())
                return Result<Json>::fail("screen.provenance", "source '" + s.label + "': " + st.error().message);
        }
        for (std::size_t j = 0; j < s.lines.size(); ++j) {
            const std::string key = std::to_string(i) + "/" + std::to_string(j);
            if (auto st = corpus.add(key, s.provenance, s.lines[j].melody); !st.ok())
                return Result<Json>::fail("screen.provenance", "source '" + s.label + "': " + st.error().message);
            keyOf[key] = {i, j};
        }
    }
    const OriginalityReport rep = screenOriginality(candidate, corpus, threshold);

    Json r = Json::object();
    r["schema"] = kScreenSchema;
    r["kind"] = "near_literal_screen";
    r["statement"] = kScreenStatement;
    r["disclaimer"] = rep.disclaimer;
    r["mode"] = screenModeName(options.mode);
    r["detector"] = detectorJson();
    Json th = Json::object();
    th["value"] = threshold;
    th["status"] = callerThreshold ? "caller_set" : "uncalibrated";
    th["rule"] = "hit when an overlap is at least the threshold; overlap = shared n-grams / n-grams of the reference line";
    th["note"] = "the default 0.35 stays uncalibrated until experiment E04 reports";
    r["threshold"] = std::move(th);

    Json songLines = Json::array();
    for (const auto& l : screenLinesOf(candidate)) songLines.push(lineJson(l.track, l.melody));
    r["song_lines"] = std::move(songLines);

    Json src = Json::array();
    for (const auto& s : sources) {
        Json e = Json::object();
        e["label"] = s.label;
        e["provenance"] = s.provenance;
        if (s.identity.isObject())
            for (const auto& [k, v] : s.identity.asObject()) e[k] = v;
        writeApproval(s, e);
        e["ppq"] = static_cast<std::int64_t>(screenReferencePpq(s));
        e["ppq_source"] = ppqSource(s);
        Json lines = Json::array();
        for (const auto& l : s.lines) lines.push(lineJson(l.track, l.melody));
        e["lines"] = std::move(lines);
        src.push(std::move(e));
    }
    r["sources"] = std::move(src);

    struct Row {
        double overlap;
        std::string source, refTrack, track;
        std::string provenance;
        double weighted = 0.0;
        ExactRun run;  // MG-1243
        std::size_t sourceIndex = 0, refLine = 0;  // MG-1244: the matched source line, for its own span
        std::vector<std::uint64_t> shared;  // MG-3383: with a background, the sequences the overlap counts
    };
    auto weightedOverlap = [&](const ScreenSource& s, std::size_t line, const std::string& track) {
        // MG-1242: summed weights of the shared n-grams over those of the reference line
        const auto refGrams = fingerprint(s.lines[line].melody, kScreenNgram).grams;
        const auto& cand = candidateGrams[track];
        double shared = 0.0, total = 0.0;
        for (auto g : refGrams) {
            const double w = weightOf(g);
            total += w;
            if (std::binary_search(cand.begin(), cand.end(), g)) shared += w;
        }
        return total > 0.0 ? sixPlaces(shared / total) : 0.0;
    };
    // MG-1243: the longest exact run of every (source line, song track) pair, over the song lines of that track.
    const auto candLines = screenLinesOf(candidate);
    // MG-3383: the sequences behind an overlap. Several song tracks can have one name; the line with this overlap is meant.
    auto sharedSequences = [&](const ScreenSource& s, std::size_t line, const std::string& track, double overlap) {
        const auto refGrams = fingerprint(s.lines[line].melody, kScreenNgram).grams;
        for (const auto& cl : candLines) {
            if (cl.track != track) continue;
            const auto songGrams = fingerprint(cl.melody, kScreenNgram).grams;
            std::vector<std::uint64_t> shared;
            std::set_intersection(songGrams.begin(), songGrams.end(), refGrams.begin(), refGrams.end(), std::back_inserter(shared));
            if (!shared.empty() && sixPlaces(static_cast<double>(shared.size()) / static_cast<double>(refGrams.size())) == overlap) return shared;
        }
        return std::vector<std::uint64_t>{};
    };
    const int songPpq = candidate.timeMap.ppq();
    std::map<std::tuple<std::size_t, std::size_t, std::string>, ExactRun> runs;
    for (std::size_t i = 0; i < sources.size(); ++i)
        for (std::size_t j = 0; j < sources[i].lines.size(); ++j)
            for (std::size_t k = 0; k < candLines.size(); ++k) {
                const auto& cl = candLines[k];
                ExactRun run = longestExactRun(cl.melody, songPpq, sources[i].lines[j].melody, screenReferencePpq(sources[i]));
                run.songLine = k;
                auto& slot = runs[{i, j, cl.track}];
                if (run.notes > slot.notes) slot = run;
            }
    std::vector<Row> rows;
    std::set<std::tuple<std::size_t, std::size_t, std::string>> rowKeys;
    double maxOverlap = 0.0;
    for (const auto& m : rep.matches) {
        auto it = keyOf.find(m.source);
        if (it == keyOf.end()) continue;
        const auto& s = sources[it->second.first];
        const double ov = sixPlaces(m.overlap);
        Row row{ov, s.label, s.lines[it->second.second].track, m.track, s.provenance};
        if (weighted) row.weighted = weightedOverlap(s, it->second.second, m.track);
        if (weighted) row.shared = sharedSequences(s, it->second.second, m.track, ov);
        const auto key = std::make_tuple(it->second.first, it->second.second, m.track);
        if (auto r2 = runs.find(key); r2 != runs.end()) row.run = r2->second;
        row.sourceIndex = it->second.first;
        row.refLine = it->second.second;
        rowKeys.insert(key);
        rows.push_back(std::move(row));
        maxOverlap = std::max(maxOverlap, ov);
    }
    bool runHit = false;
    for (const auto& [key, run] : runs) {
        if (!run.hit()) continue;
        runHit = true;
        if (rowKeys.count(key)) continue;  // a run that hits with no shared n-gram still gets its row (overlap 0)
        const auto& s = sources[std::get<0>(key)];
        Row row{0.0, s.label, s.lines[std::get<1>(key)].track, std::get<2>(key), s.provenance};
        if (weighted) row.weighted = weightedOverlap(s, std::get<1>(key), std::get<2>(key));
        row.run = run;
        row.sourceIndex = std::get<0>(key);
        row.refLine = std::get<1>(key);
        rows.push_back(std::move(row));
    }
    std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
        if (a.overlap != b.overlap) return a.overlap > b.overlap;
        // MG-3466: then the source's position and the reference line; one row per source line and song track, so total.
        return std::tie(a.source, a.refTrack, a.track, a.sourceIndex, a.refLine) < std::tie(b.source, b.refTrack, b.track, b.sourceIndex, b.refLine);
    });
    // MG-3806: the combined mode and the baseline read whole songs.
    const bool combined = options.mode == ScreenMode::Combined;
    std::vector<Composition> wholeSongs;
    std::vector<SpanReference> spanRefs;
    if (combined || options.baseline) {
        for (const auto& s : sources) wholeSongs.push_back(referenceSong(s));
        for (std::size_t i = 0; i < sources.size(); ++i) spanRefs.push_back({sources[i].label, &wholeSongs[i]});
    }
    SpanReport spans;
    if (combined) spans = findSpans(candidate, spanRefs);
    Json matches = Json::array();
    for (const auto& row : rows) {
        Json m = Json::object();
        m["source"] = row.source;
        m["provenance"] = row.provenance;
        m["reference_track"] = row.refTrack;
        m["track"] = row.track;
        m["overlap"] = row.overlap;
        m["hit"] = row.overlap >= threshold;
        if (weighted) m["weighted_overlap"] = row.weighted;
        Json run = Json::object();  // MG-1243
        run["notes"] = static_cast<std::int64_t>(row.run.notes);
        run["beats"] = row.run.beats;
        m["shared_run"] = std::move(run);
        m["run_hit"] = row.run.hit();
        Json passage = Json::object();  // MG-1244: each row's span comes from its own source line
        if (row.run.notes >= 2) {
            const auto& refSource = sources[row.sourceIndex];
            const TimeMap refMap = refSource.score ? refSource.score->timeMap : TimeMap(screenReferencePpq(refSource));
            passage["located"] = true;
            passage["song"] = spanJson(row.track, candLines[row.run.songLine].melody, row.run.songFirst, row.run.notes,
                                       candidate.timeMap);
            passage["reference"] =
                spanJson(row.refTrack, refSource.lines[row.refLine].melody, row.run.refFirst, row.run.notes, refMap);
        } else {
            passage["located"] = false;
            passage["reason"] = "no exact shared run";
        }
        m["passage"] = std::move(passage);
        if (combined && (m["hit"].asBool() || m["run_hit"].asBool()) && !spans.hits.count({row.sourceIndex, row.track})) {
            m["hit"] = false;
            m["run_hit"] = false;
            m["below_minimum_span"] = true;
        }
        if (weighted) m["classification"] = classificationJson(m["hit"].asBool() || m["run_hit"].asBool(), row.shared, backgroundPieces);
        matches.push(std::move(m));
    }
    r["matches"] = std::move(matches);
    r["max_overlap"] = maxOverlap;
    Json weighting = Json::object();  // MG-1242
    if (weighted) {
        weighting["status"] = "weighted";
        weighting["rule"] =
            "weight = 1 + ln((N + 1) / (df + 1)), N = background pieces, df = pieces whose screened lines contain the n-gram; "
            "weighted_overlap = sum of weights of shared n-grams / sum of weights of the reference line's n-grams";
        weighting["pieces"] = static_cast<std::int64_t>(options.background.size());
        Json bg = Json::array();
        for (const auto& b : options.background) {
            Json e = Json::object();
            e["label"] = b.label;
            e["provenance"] = b.provenance;
            if (b.identity.isObject())
                for (const auto& [k, v] : b.identity.asObject()) e[k] = v;
            bg.push(std::move(e));
        }
        weighting["background"] = std::move(bg);
    } else {
        weighting["status"] = "absent";
        weighting["reason"] = "no background corpus declared";
    }
    r["weighting"] = std::move(weighting);
    Json runRule = Json::object();  // MG-1243
    runRule["min_notes"] = static_cast<std::int64_t>(kScreenRunMinNotes);
    runRule["min_beats"] = static_cast<std::int64_t>(kScreenRunMinBeats);
    runRule["exact"] =
        "a step is the pitch interval, the onset distance and the two note lengths between neighbouring notes, on a "
        "480-per-quarter grid; a shared run of k notes is k-1 equal consecutive steps, at any pitch level and start time";
    runRule["rule"] = "run_hit when a shared run has at least min_notes notes and lasts at least min_beats quarter notes";
    runRule["version"] = kScreenRunVersion;
    r["run_rule"] = std::move(runRule);
    // MG-5009: the reason why a reference was not compared, "" when it was; the combined mode corrects it below.
    std::vector<std::string> notCompared(sources.size());
    const TopReach songReach = topReach(candLines, songPpq);
    for (std::size_t i = 0; i < sources.size(); ++i) {
        const TopReach ref = topReach(sources[i].lines, screenReferencePpq(sources[i]));
        if (!songReach.pitched) notCompared[i] = "song_no_pitched_notes";
        else if (!ref.pitched) notCompared[i] = "reference_no_pitched_notes";
        else if (!songReach.any()) notCompared[i] = "song_too_short";
        else if (!ref.any()) notCompared[i] = "reference_too_short";
        else if (!(songReach.ngrams && ref.ngrams) && !(songReach.run && ref.run)) notCompared[i] = "no_common_rule";
    }
    bool hit = maxOverlap >= threshold || runHit;  // overlap at six places, as each match.hit; or an absolute run hit

    if (options.mode == ScreenMode::AllVoice) {
        // MG-1241: one entry per source and representation from the shared MG-743 library over every voice line.
        r["detector"]["all_voice_note"] =
            "every voice line (MG-687 pitch-rank lines, top1..top8 and bottom1..bottom8) of every pitched track of the song and "
            "the reference; where voices cross a rank line follows the pitch rank, not the musical line";
        ReprSelection all;
        all.voices = SimVoices::All;
        const std::vector<SimRepr> reprs =  // MG-2304: --features replaces the fixed pair
            options.features.empty() ? std::vector<SimRepr>{SimRepr::Interval, SimRepr::Contour} : options.features;
        std::vector<ReprSet> cand;
        for (SimRepr k : reprs) {
            auto set = representation(candidate, k, 0, all);
            if (!set.ok()) return Result<Json>::fail(set.error().code, set.error().message);
            cand.push_back(std::move(set).take());
        }
        // MG-2633: locate copied voice runs per source before the representation entries, which say whether their
        // source was located (a whole-piece containment hit alone is not a location).
        const std::vector<NamedLine> songVoices = namedVoiceLines(candidate);
        std::vector<Composition> refSongs;
        for (const auto& source : sources) refSongs.push_back(referenceSong(source));
        std::vector<std::vector<NamedLine>> refVoices;
        for (const auto& rs : refSongs) refVoices.push_back(namedVoiceLines(rs));
        std::vector<VoiceLoc> locs;
        for (std::size_t si = 0; si < sources.size(); ++si)
            for (const auto& sv : songVoices)
                for (const auto& rv : refVoices[si]) {
                    VoiceLoc l = longestIntervalRun(sv.notes, rv.notes);
                    if (l.notes < kScreenRunMinNotes) continue;
                    l.source = si;
                    l.songTrack = sv.track;
                    l.songVoice = sv.voice;
                    l.refTrack = rv.track;
                    l.refVoice = rv.voice;
                    l.songLine = &sv.notes;
                    l.refLine = &rv.notes;
                    locs.push_back(std::move(l));
                }
        std::stable_sort(locs.begin(), locs.end(), [](const VoiceLoc& a, const VoiceLoc& b) {
            return std::tie(a.source, b.notes, a.songTrack, a.songVoice, a.refTrack, a.refVoice) <
                   std::tie(b.source, a.notes, b.songTrack, b.songVoice, b.refTrack, b.refVoice);
        });
        std::vector<int> locatedPerSource(sources.size(), 0);
        for (const auto& l : locs) ++locatedPerSource[l.source];
        Json voiceLoc = Json::object();
        Json tolerance = Json::object();
        tolerance["pitch"] = "exact consecutive intervals, transposition invariant";
        tolerance["rhythm"] = "ignored";
        tolerance["voices"] = "MG-687 pitch-rank voice lines (top1..top8, bottom1..bottom8) of every pitched track";
        tolerance["min_notes"] = static_cast<std::int64_t>(kScreenRunMinNotes);
        tolerance["mismatches"] = static_cast<std::int64_t>(0);
        voiceLoc["tolerance"] = std::move(tolerance);
        Json locEntries = Json::array();
        for (std::size_t i = 0; i < locs.size() && i < kScreenMaxVoiceLocations; ++i) {
            const VoiceLoc& l = locs[i];
            Json e = Json::object();
            e["source"] = sources[l.source].label;
            Json song = spanJson(l.songTrack, *l.songLine, l.songFirst, l.notes, candidate.timeMap);
            song["voice"] = l.songVoice;
            Json refSpan = spanJson(l.refTrack, *l.refLine, l.refFirst, l.notes, refSongs[l.source].timeMap);
            refSpan["voice"] = l.refVoice;
            e["song"] = std::move(song);
            e["reference"] = std::move(refSpan);
            e["notes"] = static_cast<std::int64_t>(l.notes);
            locEntries.push(std::move(e));
        }
        voiceLoc["entries"] = std::move(locEntries);
        voiceLoc["dropped"] = static_cast<std::int64_t>(locs.size() > kScreenMaxVoiceLocations ? locs.size() - kScreenMaxVoiceLocations : 0);
        r["voice_locations"] = std::move(voiceLoc);
        Json entries = Json::array();
        std::set<std::string> hitNames;
        for (std::size_t si = 0; si < sources.size(); ++si) {
            const auto& source = sources[si];
            const Composition& ref = refSongs[si];
            for (std::size_t k = 0; k < cand.size(); ++k) {
                auto set = representation(ref, reprs[k], 0, all);
                if (!set.ok()) return Result<Json>::fail(set.error().code, set.error().message);
                auto cmp = compareRepresentations(cand[k], set.value());
                if (!cmp.ok()) return Result<Json>::fail(cmp.error().code, cmp.error().message);
                const ReprComparison& c = cmp.value();
                Json e = Json::object();
                e["source"] = source.label;
                e["representation"] = simReprName(reprs[k]);
                e["rhythm"] = rhythmOf(reprs[k]);
                e["transposition"] = "invariant";
                e["n"] = c.n;
                e["version"] = kSimilarityReprVersion;
                e["voices"] = simVoicesName(SimVoices::All);
                e["known"] = c.known;
                e["reference_size"] = static_cast<std::int64_t>(c.sizeB);
                e["shared"] = static_cast<std::int64_t>(c.shared);
                const double containment = sixPlaces(c.containmentBinA);  // shared / reference set size
                if (c.known) e["containment"] = containment;
                const bool entryHit = c.known && containment >= threshold;
                e["hit"] = entryHit;
                e["located"] = locatedPerSource[si] > 0;
                if (locatedPerSource[si] == 0)
                    e["located_reason"] = "whole-piece containment only: no voice run of at least " +
                                          std::to_string(kScreenRunMinNotes) + " notes was found for this source";
                if (entryHit) hitNames.insert(simReprName(reprs[k]));
                entries.push(std::move(e));
            }
        }
        r["representations"] = std::move(entries);
        Json names = Json::array();
        for (const auto& n : hitNames) names.push(n);
        r["representation_hits"] = std::move(names);
        hit = hit || !hitNames.empty();
    }
    if (combined) {
        hit = spans.hit();
        for (std::size_t i = 0; i < sources.size(); ++i) {  // MG-5009: this mode has a minimum of its own
            if (notCompared[i] == "song_no_pitched_notes" || notCompared[i] == "reference_no_pitched_notes") continue;
            notCompared[i] = !spans.songCanReach ? "song_too_short" : !spans.perReference[i].canReach ? "reference_too_short" : "";
        }
        std::vector<std::optional<double>> global(sources.size());  // MG-3382
        for (const auto& row : rows) global[row.sourceIndex] = std::max(global[row.sourceIndex].value_or(0.0), row.overlap);
        Json summary = Json::array();
        for (std::size_t i = 0; i < sources.size(); ++i)
            summary.push(localSummaryEntry(sources[i].label, global[i], r["threshold"], spans.perReference[i]));
        r["local_summary"] = std::move(summary);
        r["outcome_rule"] = "hit only when a passage of a reference reaches the minimum span (spans.minimum)";
        r["spans"] = std::move(spans.spans);
        r["within_song_reuse"] = std::move(spans.reuse);
    }
    r["error_rates"] = errorRatesJson(options.mode, threshold, options.uncertainty);
    if (combined || options.baseline) r["baseline"] = pianoRollBaseline(candidate, spanRefs);
    if (options.recordReferenceSet) {  // MG-2417: the reference set behind this report, with one digest over it
        std::vector<std::array<std::string, 3>> setRows;
        for (const auto& s : sources) setRows.push_back({s.label, s.provenance, s.version.empty() ? contentVersion(s) : s.version});
        std::sort(setRows.begin(), setRows.end());
        std::string text;
        Json list = Json::array();
        for (const auto& [label, provenance, version] : setRows) {
            text += label + "\t" + provenance + "\t" + version + "\n";
            Json e = Json::object();
            e["label"] = label;
            e["provenance"] = provenance;
            e["version"] = version;
            list.push(std::move(e));
        }
        Json set = Json::object();
        set["count"] = static_cast<std::int64_t>(setRows.size());
        set["sources"] = std::move(list);
        set["digest"] = "sha256:" + sha256Hex(text);
        set["threshold"] = threshold;
        set["threshold_status"] = callerThreshold ? "caller_set" : "uncalibrated";
        r["reference_set"] = std::move(set);
    }
    const std::string songText = (part || !options.tracks.empty()) ? "the chosen part of the song" : "the song";
    Json leftOut = Json::array();
    for (std::size_t i = 0; i < sources.size(); ++i)
        if (!notCompared[i].empty()) leftOut.push(leftOutJson(sources[i].label, notCompared[i], songText, combined));
    const std::size_t left = leftOut.size();
    if (sources.empty()) r["outcome"] = "not_screened";
    else if (hit) r["outcome"] = "hit";
    else r["outcome"] = left == sources.size() ? "not_compared" : left > 0 ? "not_all_compared" : "clear";
    if (left > 0) r["left_out"] = std::move(leftOut);  // absent when every reference was compared, so such reports keep their bytes
    if (options.compareDetectors) {  // MG-2634: each subsystem's own verdict per reference, and the conflicts
        auto d = detectorComparisonJson(candidate, sources, threshold);
        if (!d.ok()) return d;
        r["detector_comparison"] = std::move(d).take();
    }
    return r;
}

// The report of the chosen tracks and representations; `part`: the song was cut to some of its bars before.
static Result<Json> screenChosen(const Composition& candidate, const std::vector<ScreenSource>& sources, double threshold,
                                 bool callerThreshold, const ScreenOptions& options, bool part);

Result<Json> originalityScreenJson(const Composition& candidate, const std::vector<ScreenSource>& sources, double threshold,
                                   bool callerThreshold, const ScreenOptions& options) {
    if (options.firstBar != 0 || options.lastBar != 0) {  // MG-2634: the screen of a chosen part of the song
        const int bars = candidate.endTick() > 0 ? candidate.timeMap.tickToBar(candidate.endTick() - 1).bar + 1 : 0;
        if (options.firstBar < 1 || options.lastBar < options.firstBar)
            return Result<Json>::fail("screen.scope", "bars " + std::to_string(options.firstBar) + "-" + std::to_string(options.lastBar) +
                                                          ": the first bar must be at least 1 and not after the last; nothing was screened");
        if (options.lastBar > bars)
            return Result<Json>::fail("screen.scope", "bars " + std::to_string(options.firstBar) + "-" + std::to_string(options.lastBar) +
                                                          " are outside the song (" + std::to_string(bars) + " bars); nothing was screened");
        const Tick from = candidate.timeMap.barToTick(options.firstBar - 1), to = candidate.timeMap.barToTick(options.lastBar);
        Composition part = candidate;
        std::size_t inside = 0;
        for (auto& t : part.tracks) {
            std::erase_if(t.notes, [&](const Note& n) { return n.start < from || n.start >= to; });
            const bool screened = pitchedTrack(t) && (options.tracks.empty() || std::find(options.tracks.begin(), options.tracks.end(), t.name) != options.tracks.end());
            if (screened) inside += t.notes.size();
        }
        ScreenOptions whole = options;
        whole.firstBar = whole.lastBar = 0;
        auto r = screenChosen(part, sources, threshold, callerThreshold, whole, true);
        if (!r.ok()) return r;
        Json out = std::move(r).take();
        Json scope = Json::object();
        Json tracks = Json::array();
        for (const auto& n : options.tracks) tracks.push(n);
        scope["tracks"] = std::move(tracks);
        scope["bars"] = Json(JsonArray{Json(static_cast<std::int64_t>(options.firstBar)), Json(static_cast<std::int64_t>(options.lastBar))});
        if (inside == 0) {
            out["outcome"] = "not_screened";
            scope["reason"] = "no notes of the screened tracks start in these bars";
        }
        out["scope"] = std::move(scope);
        return out;
    }
    return screenChosen(candidate, sources, threshold, callerThreshold, options, false);
}

static Result<Json> screenChosen(const Composition& candidate, const std::vector<ScreenSource>& sources, double threshold,
                                 bool callerThreshold, const ScreenOptions& options, bool part) {
    if (options.tracks.empty() && options.features.empty()) return screenReport(candidate, sources, threshold, callerThreshold, options, part);
    // MG-2304: a restriction screens only the named candidate tracks (the references stay whole) and, in all_voice,
    // only the named representations.
    if (options.tracks.size() > kMaxScreenTracks)
        return Result<Json>::fail("screen.tracks", "name 1 to " + std::to_string(kMaxScreenTracks) + " tracks");
    std::set<std::string> named;
    for (const auto& n : options.tracks) {
        if (n.empty() || n.size() > kMaxScreenLabelBytes)
            return Result<Json>::fail("screen.tracks", "a track name must have 1 to " + std::to_string(kMaxScreenLabelBytes) + " bytes");
        if (!named.insert(n).second) return Result<Json>::fail("screen.tracks", "track '" + n + "' is named twice");
    }
    std::set<SimRepr> seen;
    for (SimRepr f : options.features)
        if (!seen.insert(f).second) return Result<Json>::fail("screen.features", std::string("feature '") + simReprName(f) + "' is named twice");
    if (!options.features.empty() && options.mode != ScreenMode::AllVoice)
        return Result<Json>::fail("screen.features_mode", "features choose the representations of the all_voice mode only");
    Composition restricted = candidate;
    if (!options.tracks.empty()) {
        for (const auto& n : options.tracks)
            if (std::none_of(candidate.tracks.begin(), candidate.tracks.end(), [&](const Track& t) { return t.name == n; }))
                return Result<Json>::fail("screen.unknown_track", "the song has no track '" + n + "'");
        std::erase_if(restricted.tracks, [&](const Track& t) { return !named.count(t.name); });
        if (std::none_of(restricted.tracks.begin(), restricted.tracks.end(), pitchedTrack))
            return Result<Json>::fail("screen.no_pitched_track", "the named tracks are all drum or percussion tracks; nothing to screen");
    }
    auto r = screenReport(restricted, sources, threshold, callerThreshold, options, part);
    if (!r.ok()) return r;
    Json out = std::move(r).take();
    Json to = Json::object();
    Json tracks = Json::array();
    for (const auto& n : options.tracks) tracks.push(n);
    Json features = Json::array();
    for (SimRepr f : options.features) features.push(simReprName(f));
    to["tracks"] = std::move(tracks);
    to["features"] = std::move(features);
    out["restricted_to"] = std::move(to);
    return out;
}

}  // namespace mg::analysis
