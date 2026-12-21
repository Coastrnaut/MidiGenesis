// MG-3046 core.theme_search.returns_and_distractors: the motif report (MG-1480 theme search, midigenesis.theme_search_report.v1)
// finds the transposed, inverted and rhythm-altered returns of a theme (analysis::themeReturns: whole-theme hits) and
// matches none of six look-alike distractors in the same song; an oracle over the report must pass on that song and reject three planted runs. Contract:
// specs/3046-mg-3046-cap-evaluation-metrics-motif-report-eng/contracts/returns-and-distractors.md. The theme search and
// its report are unchanged. Offline, Qt-free.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/theme_search.h"

using namespace mg;

namespace {

constexpr Tick kBar = 1920, kQ = 480;
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

Note nt(Tick start, Tick duration, int pitch) {
    Note n;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    n.velocity = 80;
    return n;
}

std::vector<Note> line(Tick start, const std::vector<int>& pitches, const std::vector<Tick>& durations) {
    std::vector<Note> out;
    Tick t = start;
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        out.push_back(nt(t, durations[i], pitches[i]));
        t += durations[i];
    }
    return out;
}

const std::vector<int> kTheme = {60, 64, 67, 65, 62};  // C E G F D (original)
const std::vector<Tick> kQuarters(5, kQ);

struct Expected {
    std::string name, track;
    Tick start;
    std::string family;
    std::vector<std::string> types;
};
struct Distractor {
    std::string name, track;
    Tick start, end;
};

struct Planted {
    Composition song;
    std::vector<Expected> returns;
    std::vector<Distractor> distractors;
};

Track track(StableId id, const char* name, TrackRole role) {
    Track t;
    t.id = id;
    t.name = name;
    t.role = role;
    return t;
}

void add(Track& t, const std::vector<Note>& notes) {
    for (const auto& n : notes) t.notes.push_back(n);
    t.sortEvents();
}

// The song of FR-001: source at bar 0, returns at bars 2, 4 and 6, distractors at bars 8..18 (two bars each).
Planted plantedSong() {
    Planted p;
    Track lead = track(1, "Lead", TrackRole::Lead), strings = track(2, "Strings", TrackRole::Strings),
          bass = track(3, "Bass", TrackRole::Bass), keys = track(4, "Keys", TrackRole::Piano), guitar = track(5, "Guitar", TrackRole::Guitar);
    add(lead, line(0, kTheme, kQuarters));
    add(lead, line(2 * kBar, {67, 71, 74, 72, 69}, kQuarters));                       // transposed +7
    add(strings, line(4 * kBar, {60, 56, 53, 55, 58}, kQuarters));                   // inverted around C
    add(bass, line(6 * kBar, {36, 40, 43, 41, 38}, {720, 240, 960, 480, 480}));      // rhythm-altered, same pitches
    p.returns = {{"transposed", "Lead", 2 * kBar, "direct", {"transposed"}},
                 {"inverted", "Strings", 4 * kBar, "inverted", {"inverted"}},
                 {"rhythm_altered", "Bass", 6 * kBar, "direct", {"re_rhythmed", "varied", "augmented", "diminished"}}};
    const auto distractor = [&](const char* name, Track& t, int bar, const std::vector<int>& pitches, const std::vector<Tick>& durs) {
        add(t, line(bar * kBar, pitches, durs));
        p.distractors.push_back({name, t.name, bar * kBar, (bar + 2) * kBar});
    };
    distractor("same_rhythm_other_contour", keys, 8, {60, 62, 60, 59, 60}, kQuarters);
    distractor("same_contour_other_intervals", keys, 10, {60, 65, 71, 69, 60}, kQuarters);
    distractor("retrograde", keys, 12, {62, 65, 67, 64, 60}, kQuarters);
    distractor("shuffled_pitches", guitar, 14, {67, 60, 65, 62, 64}, kQuarters);
    distractor("near_miss", guitar, 16, {60, 64, 67, 68, 66}, kQuarters);
    distractor("two_note_fragment", guitar, 18, {60, 64}, {kQ, kQ});
    for (Track* t : {&lead, &strings, &bass, &keys, &guitar}) p.song.tracks.push_back(*t);
    return p;
}

std::vector<Note> themeOf(const Composition&) { return line(0, kTheme, kQuarters); }

// FR-002: missing returns and returns inside distractor spans; empty = pass. Reads the report's returns (themeReturns:
// whole-theme hits); fragment hits are development and are counted separately.
std::vector<std::string> oracle(const analysis::ThemeSearchReport& report, const Planted& p) {
    std::vector<std::string> out;
    analysis::ThemeSearchReport r;
    r.hits = analysis::themeReturns(report);
    for (const auto& e : p.returns) {
        int found = 0;
        for (const auto& h : r.hits)
            if (h.track == e.track && h.startTick == e.start && h.family == e.family)
                for (const auto& ty : e.types) found += ty == h.type;
        if (found != 1) out.push_back("missing " + e.name + " return (" + std::to_string(found) + " matching hits)");
    }
    for (const auto& d : p.distractors)
        for (const auto& h : r.hits)
            if (h.track == d.track && h.startTick >= d.start && h.startTick < d.end)
                out.push_back("distractor " + d.name + " matched as " + h.family + "/" + h.type);
    return out;
}

bool has(const std::vector<std::string>& problems, const std::string& what) {
    for (const auto& s : problems)
        if (s.find(what) != std::string::npos) return true;
    return false;
}

std::vector<std::string> run(const Planted& p, const char* label) {
    auto r = analysis::searchTheme(p.song, themeOf(p.song));
    if (!r.ok()) return {std::string("search failed: ") + r.error().code};
    const auto problems = oracle(r.value(), p);
    std::printf("%s: %zu hits, %zu problem(s)\n", label, r.value().hits.size(), problems.size());
    for (const auto& s : problems) std::printf("  problem: %s\n", s.c_str());
    return problems;
}

void replaceNotes(Composition& c, const std::string& trackName, Tick from, Tick to, const std::vector<Note>& with) {
    for (auto& t : c.tracks)
        if (t.name == trackName) {
            std::vector<Note> kept;
            for (const auto& n : t.notes)
                if (n.start < from || n.start >= to) kept.push_back(n);
            for (const auto& n : with) kept.push_back(n);
            t.notes = kept;
            t.sortEvents();
        }
}

}  // namespace

MG_TEST_MAIN(theme_search_distractors_check) {
    const Planted p = plantedSong();
    auto r = analysis::searchTheme(p.song, themeOf(p.song));
    check(r.ok(), "theme search runs");
    if (!r.ok()) return 1;
    for (const auto& h : r.value().hits)
        std::printf("  hit %s/%s %s %s start=%lld semis=%d source=%d\n", h.track.c_str(), h.voice.c_str(), h.family.c_str(), h.type.c_str(),
                    static_cast<long long>(h.startTick), h.semitones, h.source ? 1 : 0);
    const auto problems = run(p, "planted song");
    check(problems.empty(), "the planted song: every return found, no distractor matched");
    {  // themeReturns keeps whole-theme hits only: the three returns, no source, no fragment.
        const auto ret = analysis::themeReturns(r.value());
        std::size_t fragments = 0;
        for (const auto& h : r.value().hits) fragments += h.type == "fragmented" || h.type == "inverted_fragmented";
        std::printf("returns %zu, fragment hits %zu (development, not returns)\n", ret.size(), fragments);
        check(ret.size() == 3, "the report has exactly the three returns (got " + std::to_string(ret.size()) + ")");
        for (const auto& h : ret) check(!h.source && h.type != "fragmented" && h.type != "inverted_fragmented", "a return is a whole-theme hit");
    }

    {  // US1-AS3: deterministic report
        auto again = analysis::searchTheme(p.song, themeOf(p.song));
        check(again.ok() && analysis::themeSearchReportJson(again.value()).dump(1) == analysis::themeSearchReportJson(r.value()).dump(1),
              "the report is identical on a second run");
    }
    int rejected = 0;
    {  // US2-AS1: inverted return removed
        Planted q = p;
        replaceNotes(q.song, "Strings", 4 * kBar, 6 * kBar, {});
        const bool ok = has(run(q, "planted: inverted return removed"), "missing inverted");
        check(ok, "planted: a removed inverted return is rejected");
        rejected += ok;
    }
    {  // US2-AS2: the retrograde distractor replaced by a real transposed copy
        Planted q = p;
        replaceNotes(q.song, "Keys", 12 * kBar, 14 * kBar, line(12 * kBar, {62, 66, 69, 67, 64}, kQuarters));
        const bool ok = has(run(q, "planted: retrograde replaced by a transposed copy"), "distractor retrograde matched");
        check(ok, "planted: a distractor turned into a return is rejected");
        rejected += ok;
    }
    {  // US2-AS3: rhythm-altered return reordered
        Planted q = p;
        replaceNotes(q.song, "Bass", 6 * kBar, 8 * kBar, line(6 * kBar, {41, 36, 38, 43, 40}, {720, 240, 960, 480, 480}));
        const bool ok = has(run(q, "planted: rhythm-altered return reordered"), "missing rhythm_altered");
        check(ok, "planted: a reordered rhythm-altered return is rejected");
        rejected += ok;
    }
    if (failures) {
        std::printf("theme_search_distractors_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("theme_search_distractors_check: OK (%zu hits, %zu returns, %zu distractors, %d planted runs rejected)\n",
                r.value().hits.size(), p.returns.size(), p.distractors.size(), rejected);
    return 0;
}
