// MG-1264 exact bar repetition of leads (see lead_repetition.h).
#include "midigenesis/analysis/lead_repetition.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/analysis/analysis.h"

namespace mg::analysis {

namespace {

bool isPercussion(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel; }

std::vector<Note> playedNotes(const std::vector<Note>& notes) {
    std::vector<Note> out;
    std::copy_if(notes.begin(), notes.end(), std::back_inserter(out), [](const Note& n) { return n.duration > 0; });
    return out;
}

// Bars from 0 to the last bar with a note start. Equal bars have equal codes; a silent bar has hasNotes false.
struct BarCodes {
    std::vector<int> code;
    std::vector<bool> hasNotes;
};

BarCodes barCodes(const Composition& c, const std::vector<Note>& notes) {
    using BarNotes = std::set<std::array<Tick, 3>>;  // start in bar, duration, pitch
    std::map<int, BarNotes> byBar;
    for (const auto& n : notes) {
        const BarPosition at = c.timeMap.tickToBar(n.start);
        byBar[at.bar].insert({at.tickInBar, n.duration, static_cast<Tick>(n.pitch)});
    }
    BarCodes out;
    std::map<std::pair<Tick, BarNotes>, int> known;  // bar length and notes -> code
    const int bars = byBar.rbegin()->first + 1;
    for (int b = 0; b < bars; ++b) {
        const auto it = byBar.find(b);
        std::pair<Tick, BarNotes> content{c.timeMap.ticksPerBar(b), it == byBar.end() ? BarNotes{} : it->second};
        const int next = static_cast<int>(known.size());
        out.hasNotes.push_back(!content.second.empty());
        out.code.push_back(known.emplace(std::move(content), next).first->second);
    }
    return out;
}

// Longest block of bars [i - L + 1, i] that comes back as [j - L + 1, j] with j - i >= L, first and last bar not silent.
int longestExactRepeat(const BarCodes& bars) {
    const std::size_t n = std::min(bars.code.size(), static_cast<std::size_t>(kRepeatSearchBars));
    std::vector<std::size_t> nextWithNotes(n);  // first bar >= b with notes (the last bar searched may be silent)
    for (std::size_t b = n; b-- > 0;) nextWithNotes[b] = bars.hasNotes[b] || b + 1 == n ? b : nextWithNotes[b + 1];
    std::vector<std::size_t> run(n + 1, 0);  // run[j + 1]: equal bars ending at (i, j)
    std::size_t best = 0;
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = n; j-- > i + 1;) {  // downwards, so run[j] still belongs to bar i - 1
            run[j + 1] = bars.code[i] == bars.code[j] ? run[j] + 1 : 0;
            if (run[j + 1] == 0 || !bars.hasNotes[i]) continue;
            const std::size_t length = std::min(run[j + 1], j - i);
            best = std::max(best, i + 1 - nextWithNotes[i + 1 - length]);
        }
    return static_cast<int>(best);
}

// MG-2996: per bar, its notes' bar keys with their written events, sorted; a bar copies another as a marked copy when
// the bars are equal and every note pairs with a note of the same written event (none untraced).
using BarRoots = std::map<int, std::vector<std::pair<std::array<Tick, 3>, std::string>>>;
BarRoots barRoots(const Composition& c, const std::vector<Note>& notes, const std::map<StableId, std::string>& roots) {
    BarRoots out;
    for (const auto& n : notes) {
        const BarPosition at = c.timeMap.tickToBar(n.start);
        const auto it = roots.find(n.id);
        out[at.bar].push_back({{at.tickInBar, n.duration, static_cast<Tick>(n.pitch)}, it == roots.end() ? std::string() : it->second});
    }
    for (auto& [bar, list] : out) std::sort(list.begin(), list.end());
    return out;
}
bool markedCopyOf(const BarCodes& bars, const BarRoots& roots, std::size_t bar, std::size_t earlier) {
    if (bars.code[bar] != bars.code[earlier] || !bars.hasNotes[bar]) return false;
    const auto a = roots.find(static_cast<int>(bar)), b = roots.find(static_cast<int>(earlier));
    if (a == roots.end() || b == roots.end() || a->second.size() != b->second.size()) return false;
    for (std::size_t i = 0; i < a->second.size(); ++i)
        if (a->second[i].second.empty() || a->second[i] != b->second[i]) return false;
    return true;
}

LeadRepetition measure(const Composition& c, const std::vector<Note>& notes, const std::map<StableId, std::string>* roots = nullptr) {
    LeadRepetition r;
    const BarCodes bars = barCodes(c, notes);
    int run = 0;
    for (std::size_t b = 0; b < bars.code.size(); ++b) {
        if (bars.hasNotes[b]) ++r.bars;
        const bool copy = b > 0 && bars.hasNotes[b] && bars.code[b] == bars.code[b - 1];
        run = copy ? run + 1 : 0;
        if (copy) ++r.barCopies;
        if (run > r.maxConsecutiveBarCopies) {
            r.maxConsecutiveBarCopies = run;
            r.runFirstBar = static_cast<int>(b) - run;
        }
    }
    r.barCopyShare = static_cast<double>(r.barCopies) / static_cast<double>(r.bars);
    r.longestExactRepeatBars = longestExactRepeat(bars);
    if (roots) {  // MG-2996
        r.traced = true;
        const BarRoots written = barRoots(c, notes, *roots);
        int unmarked = 0;
        std::set<int> different;
        for (std::size_t b = 0; b < bars.code.size(); ++b) {
            const bool copy = b > 0 && bars.hasNotes[b] && bars.code[b] == bars.code[b - 1];
            const bool marked = copy && markedCopyOf(bars, written, b, b - 1);
            if (marked) ++r.markedBarCopies;
            unmarked = copy && !marked ? unmarked + 1 : 0;
            if (unmarked > r.unmarkedRun) {
                r.unmarkedRun = unmarked;
                r.unmarkedRunFirstBar = static_cast<int>(b) - unmarked;
            }
            if (!bars.hasNotes[b]) continue;
            different.insert(bars.code[b]);
            bool equalsEarlier = false, explained = false;
            for (std::size_t e = 0; e < b; ++e)
                if (bars.code[e] == bars.code[b]) {
                    equalsEarlier = true;
                    explained = explained || markedCopyOf(bars, written, b, e);
                }
            if (equalsEarlier && !explained) ++r.unmarkedCopies;
        }
        r.distinctBars = static_cast<int>(different.size());
        r.loopFilled = r.bars >= 16 && (r.bars - r.unmarkedCopies) * 2 < r.bars;
    }
    return r;
}

Finding loopingFinding(const Composition& c, const LeadRepetition& r, const std::vector<Note>& notes) {
    const int runCopies = r.traced ? r.unmarkedRun : r.maxConsecutiveBarCopies;  // MG-2996: marked copies break the run
    const int first = r.traced ? r.unmarkedRunFirstBar : r.runFirstBar, last = first + runCopies;
    const Tick from = c.timeMap.barToTick(first), to = c.timeMap.barToTick(last + 1);
    std::vector<StableId> ids;
    for (const auto& n : notes)
        if (n.start >= from && n.start < to) ids.push_back(n.id);
    const std::string copies = std::to_string(runCopies);
    const std::string where = "bars " + std::to_string(first + 1) + "-" + std::to_string(last + 1);
    Finding f;
    f.code = "melody.looping";
    f.severity = FindingSeverity::Advisory;
    f.status = FindingStatus::Violated;
    f.requested = "fewer than " + std::to_string(kLoopingBarCopies) + " bar copies in a row";
    f.actual = copies + " bar copies in a row (" + where + ")";
    f.evidence = "notes";
    f.location = locateNotes(c, r.track, std::move(ids), from, to);
    f.message = r.name + " plays the same bar " + std::to_string(runCopies + 1) + " times in a row (" + where + ")";
    f.extra["first_bar"] = Json(first + 1);
    f.extra["last_bar"] = Json(last + 1);
    f.extra["bar_copies"] = Json(runCopies);
    return f;
}

// MG-2996: the lead is mostly bars it has already played, written out again rather than marked as a repeat.
Finding loopFilledFinding(const Composition& c, const LeadRepetition& r, const std::vector<Note>& notes) {
    std::vector<StableId> ids;
    for (const auto& n : notes) ids.push_back(n.id);
    Finding f;
    f.code = "melody.loop_filled";
    f.severity = FindingSeverity::Advisory;
    f.status = FindingStatus::Violated;
    const std::string again = std::to_string(r.unmarkedCopies) + " of " + std::to_string(r.bars) + " sounding bars are written out again";
    f.requested = "at most half of the sounding bars written out again (from 16 sounding bars)";
    f.actual = again;
    f.evidence = "notes";
    f.location = locateNotes(c, r.track, std::move(ids), 0, c.endTick());
    f.message = r.name + ": " + again;
    f.extra["distinct_bars"] = Json(r.distinctBars);
    f.extra["unmarked_copies"] = Json(r.unmarkedCopies);
    f.extra["sounding_bars"] = Json(r.bars);
    return f;
}

}  // namespace

namespace {
LeadRepetitionReport leadRepetitionOf(const Composition& c, const std::map<StableId, std::string>* roots) {
    LeadRepetitionReport report;
    std::vector<Finding> loopFilled;  // MG-2996: after the melody.looping findings
    auto add = [&](int track, std::string name, const char* source, std::vector<std::string> tracks, const std::vector<Note>& notes) {
        LeadRepetition r = measure(c, notes, roots);
        r.track = track;
        r.name = std::move(name);
        r.source = source;
        r.tracks = std::move(tracks);
        if ((r.traced ? r.unmarkedRun : r.maxConsecutiveBarCopies) >= kLoopingBarCopies) report.findings.push_back(loopingFinding(c, r, notes));
        if (r.loopFilled) loopFilled.push_back(loopFilledFinding(c, r, notes));
        report.leads.push_back(std::move(r));
    };
    auto done = [&]() -> LeadRepetitionReport& {
        for (auto& f : loopFilled) report.findings.push_back(std::move(f));
        return report;
    };
    for (std::size_t t = 0; t < c.tracks.size(); ++t) {
        const Track& track = c.tracks[t];
        if (track.role != TrackRole::Lead || isPercussion(track)) continue;
        const auto notes = playedNotes(track.notes);
        if (!notes.empty()) add(static_cast<int>(t), track.name, "lead", {track.name}, notes);
    }
    if (!report.leads.empty()) return done();

    const auto line = playedNotes(melodyNotes(c));
    if (line.empty()) {
        report.reason = "no Lead track and no melody line";
        return report;
    }
    const auto names = melodySource(c).tracks;
    int only = -1;  // the one track of the line, when it is one
    if (names.size() == 1)
        for (std::size_t t = 0; t < c.tracks.size(); ++t)
            if (c.tracks[t].name == names.front()) {
                only = static_cast<int>(t);
                break;
            }
    add(only, only >= 0 ? names.front() : "melody line", "melody_line", names, line);
    return done();
}
}  // namespace

LeadRepetitionReport leadRepetition(const Composition& c) { return leadRepetitionOf(c, nullptr); }
LeadRepetitionReport leadRepetition(const Composition& c, const std::map<StableId, std::string>& rootEventByNote) {
    return leadRepetitionOf(c, &rootEventByNote);
}

Json leadRepetitionJson(const LeadRepetitionReport& report) {
    Json j = Json::object();
    j["schema"] = kLeadRepetitionSchema;
    Json leads = Json::array();
    for (const auto& r : report.leads) {
        Json l = Json::object();
        l["track"] = Json(r.track);
        l["name"] = r.name;
        l["source"] = r.source;
        if (r.source != "lead") {
            Json names = Json::array();
            for (const auto& n : r.tracks) names.push(n);
            l["tracks"] = names;
        }
        l["bars"] = Json(r.bars);
        l["bar_copies"] = Json(r.barCopies);
        l["bar_copy_share"] = Json(r.barCopyShare);
        l["longest_exact_repeat_bars"] = Json(r.longestExactRepeatBars);
        l["max_consecutive_bar_copies"] = Json(r.maxConsecutiveBarCopies);
        if (r.traced) {  // MG-2996: only with a trace
            l["traced"] = Json(true);
            l["marked_bar_copies"] = Json(r.markedBarCopies);
            l["distinct_bars"] = Json(r.distinctBars);
            l["unmarked_copies"] = Json(r.unmarkedCopies);
            if (r.loopFilled)
                l["loop_filled"] = Json(JsonObject{
                    {"distinct_bars", Json(r.distinctBars)}, {"unmarked_copies", Json(r.unmarkedCopies)}, {"sounding_bars", Json(r.bars)}});
        }
        leads.push(l);
    }
    j["leads"] = leads;
    if (!report.reason.empty()) j["reason"] = report.reason;
    Json findings = Json::array();
    for (const auto& f : report.findings) findings.push(findingJson(f));
    j["findings"] = findings;
    j["note"] = "exact repetition of whole bars; a loop of two or more different bars is not flagged; not a quality judgement";
    return j;
}

}  // namespace mg::analysis
