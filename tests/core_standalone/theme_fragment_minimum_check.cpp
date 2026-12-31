// MG-3845 core.mg3845_theme_fragment_minimum: the theme search report version 2 (midigenesis.theme_search_report.v2) needs
// fragments of at least themeFragmentMinimumV2 theme notes (4 of 5 here, version 1: 2). On the MG-3046 song with two
// planted four-note fragments (one direct, one inverted) version 2 finds no hit in the six look-alike distractors, both
// planted fragments and the three returns; version 1 of the unplanted MG-3046 song is byte-identical to before (fixed JSON
// hash); the change is named in the report; an unknown version is refused; the oracle rejects two planted bad runs.
// Contract: specs/3845-mg-3845-theme-fragment-minimum-length/contracts/theme-report-v2.md. Offline, Qt-free.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/theme_search.h"
#include "midigenesis/core/project.h"

using namespace mg;

namespace {

constexpr Tick kBar = 1920, kQ = 480;
// sha256 of themeSearchReportJson(v1 report of the unplanted MG-3046 song).dump(1); the v1 code path is unchanged by MG-3845.
constexpr const char* kV1ReportSha256 = "0029ef3275b4ede284a5de2a069027979e575f30381e428efd75e1827eb82b76";
constexpr std::size_t kV1FragmentHits = 15;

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

const std::vector<int> kTheme = {60, 64, 67, 65, 62};  // C E G F D, as MG-3046
const std::vector<Tick> kQuarters(5, kQ);

struct Span {
    std::string name, track;
    Tick start, end;
};
struct Return {
    std::string name, track;
    Tick start;
    std::string family;
};
struct Fragment {
    std::string name, track;
    Tick start;
    std::string family, type;
    int notes;
};
struct Song {
    Composition song;
    std::vector<Return> returns;
    std::vector<Span> distractors;
    std::vector<Fragment> fragments;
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

// The MG-3046 song (theme_search_distractors_check.cpp), plus, when planted, a Brass track with a direct four-note
// fragment at bar 20 (C E G F up a tone) and an inverted four-note fragment at bar 22 (C G# F G up a tone).
Song makeSong(bool planted) {
    Song p;
    Track lead = track(1, "Lead", TrackRole::Lead), strings = track(2, "Strings", TrackRole::Strings),
          bass = track(3, "Bass", TrackRole::Bass), keys = track(4, "Keys", TrackRole::Piano), guitar = track(5, "Guitar", TrackRole::Guitar);
    add(lead, line(0, kTheme, kQuarters));
    add(lead, line(2 * kBar, {67, 71, 74, 72, 69}, kQuarters));
    add(strings, line(4 * kBar, {60, 56, 53, 55, 58}, kQuarters));
    add(bass, line(6 * kBar, {36, 40, 43, 41, 38}, {720, 240, 960, 480, 480}));
    p.returns = {{"transposed", "Lead", 2 * kBar, "direct"}, {"inverted", "Strings", 4 * kBar, "inverted"}, {"rhythm_altered", "Bass", 6 * kBar, "direct"}};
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
    if (planted) {
        Track brass = track(6, "Brass", TrackRole::Brass);
        add(brass, line(20 * kBar, {62, 66, 69, 67}, {kQ, kQ, kQ, kQ}));
        add(brass, line(22 * kBar, {62, 58, 55, 57}, {kQ, kQ, kQ, kQ}));
        p.song.tracks.push_back(brass);
        p.fragments = {{"direct", "Brass", 20 * kBar, "direct", "fragmented", 4}, {"inverted", "Brass", 22 * kBar, "inverted", "inverted_fragmented", 4}};
    }
    return p;
}

std::vector<Note> theme() { return line(0, kTheme, kQuarters); }

std::size_t fragmentHits(const analysis::ThemeSearchReport& r) {
    std::size_t n = 0;
    for (const auto& h : r.hits) n += h.type == "fragmented" || h.type == "inverted_fragmented";
    return n;
}

// Problems of a version 2 report: any hit in a distractor span, a missing planted fragment, a missing return.
std::vector<std::string> oracle(const analysis::ThemeSearchReport& r, const Song& p) {
    std::vector<std::string> out;
    for (const auto& d : p.distractors)
        for (const auto& h : r.hits)
            if (h.track == d.track && h.startTick >= d.start && h.startTick < d.end)
                out.push_back("distractor " + d.name + " hit as " + h.family + "/" + h.type);
    for (const auto& f : p.fragments) {
        int found = 0;
        for (const auto& h : r.hits)
            found += h.track == f.track && h.startTick == f.start && h.family == f.family && h.type == f.type && h.matchedNotes == f.notes;
        if (found != 1) out.push_back("missing planted " + f.name + " fragment (" + std::to_string(found) + " matching hits)");
    }
    const auto ret = analysis::themeReturns(r);
    for (const auto& e : p.returns) {
        int found = 0;
        for (const auto& h : ret) found += h.track == e.track && h.startTick == e.start && h.family == e.family;
        if (found != 1) out.push_back("missing " + e.name + " return (" + std::to_string(found) + " matching hits)");
    }
    return out;
}

bool has(const std::vector<std::string>& problems, const std::string& what) {
    for (const auto& s : problems)
        if (s.find(what) != std::string::npos) return true;
    return false;
}

void print(const analysis::ThemeSearchReport& r, const char* label) {
    std::printf("%s: %zu hits, %zu fragment hits, minimum %d\n", label, r.hits.size(), fragmentHits(r), r.minFragmentNotes);
    for (const auto& h : r.hits)
        std::printf("  hit %s %s/%s start=%lld matched=%d/%d\n", h.track.c_str(), h.family.c_str(), h.type.c_str(), static_cast<long long>(h.startTick),
                    h.matchedNotes, h.themeNotes);
}

}  // namespace

MG_TEST_MAIN(theme_fragment_minimum_check) {
    // FR-001: the minimum rule.
    struct Row {
        int n, m, want;
    };
    for (const Row& row : {Row{5, 2, 4}, Row{4, 2, 3}, Row{3, 2, 3}, Row{8, 2, 6}, Row{12, 2, 9}, Row{20, 2, 15}, Row{5, 4, 4}, Row{8, 7, 7}, Row{5, 5, 4}, Row{8, 20, 7}, Row{2, 2, 2}})
        check(analysis::themeFragmentMinimumV2(row.n, row.m) == row.want,
              "minimum for " + std::to_string(row.n) + " notes, caller " + std::to_string(row.m) + " is " + std::to_string(row.want));

    // FR-003 / US2: version 1 of the unplanted MG-3046 song is unchanged.
    const Song base = makeSong(false);
    auto v1 = analysis::searchTheme(base.song, theme());
    check(v1.ok(), "version 1 search runs");
    if (!v1.ok()) return 1;
    print(v1.value(), "version 1");
    const Json j1 = analysis::themeSearchReportJson(v1.value());
    const std::string h1 = sha256Hex(j1.dump(1));
    std::printf("version 1 report sha256 %s\n", h1.c_str());
    check(h1 == kV1ReportSha256, "the version 1 report is byte-identical to before MG-3845");
    check(fragmentHits(v1.value()) == kV1FragmentHits, "version 1 has " + std::to_string(kV1FragmentHits) + " fragment hits");
    check(j1["schema"].asString() == analysis::kThemeSearchReportSchema && !j1.contains("report_version") && !j1.contains("changes") &&
              !j1.contains("min_fragment_notes"),
          "the version 1 report has the v1 schema and no version 2 keys");
    for (const auto& d : base.distractors) {
        int hits = 0;
        for (const auto& h : v1.value().hits) hits += h.track == d.track && h.startTick >= d.start && h.startTick < d.end;
        check(hits >= 1, "version 1 has a fragment hit in distractor " + d.name);
    }
    auto v1explicit = analysis::searchTheme(base.song, theme(), {}, 1);
    check(v1explicit.ok() && analysis::themeSearchReportJson(v1explicit.value()).dump(1) == j1.dump(1), "version 1 chosen explicitly is the same report");

    // FR-001/FR-004 / US1: version 2 of the planted song.
    const Song p = makeSong(true);
    auto v2 = analysis::searchTheme(p.song, theme(), {}, 2);
    check(v2.ok(), "version 2 search runs");
    if (!v2.ok()) return 1;
    print(v2.value(), "version 2");
    const auto problems = oracle(v2.value(), p);
    for (const auto& s : problems) std::printf("  problem: %s\n", s.c_str());
    check(problems.empty(), "version 2: no distractor hit, both planted fragments and the three returns found");
    {  // the planted fragments are below the version 1 minimum too: version 1 also finds them (control)
        auto v1p = analysis::searchTheme(p.song, theme());
        check(v1p.ok() && has(oracle(v1p.value(), p), "distractor"), "version 1 of the planted song still hits the distractors (control)");
    }

    // FR-002: the change is named.
    const Json j2 = analysis::themeSearchReportJson(v2.value());
    check(j2["schema"].asString() == analysis::kThemeSearchReportSchemaV2, "version 2 schema");
    check(j2["report_version"].asInt() == 2, "report_version 2");
    check(j2["min_fragment_notes"].asInt() == 4, "min_fragment_notes 4 for a five-note theme");
    check(j2["options"]["min_fragment_notes"].asInt() == 4, "the options show the minimum the search ran with");
    const std::string change = j2["changes"].size() == 1 ? j2["changes"].asArray()[0].asString() : std::string();
    std::printf("change: %s\n", change.c_str());
    check(change == "MG-3845: fragments need at least 4 of 5 theme notes (version 1: 2)", "the change entry names MG-3845, 4 of 5 and the version 1 minimum");
    auto again = analysis::searchTheme(p.song, theme(), {}, 2);
    check(again.ok() && analysis::themeSearchReportJson(again.value()).dump(1) == j2.dump(1), "the version 2 report is identical on a second run");

    // A theme of three notes: two of its notes are a single interval, which any line has, so version 2 has no fragments of it.
    {
        const std::vector<Note> shortTheme = line(0, {60, 64, 67}, {kQ, kQ, kQ});  // C E G
        Composition song;
        Track lead = track(1, "Lead", TrackRole::Lead), other = track(2, "Other", TrackRole::Guitar);
        add(lead, shortTheme);
        add(other, line(4 * kBar, {62, 65, 69, 67, 71, 69, 72, 71}, std::vector<Tick>(8, kQ)));  // D F A G B A C B
        song.tracks = {lead, other};
        auto one = analysis::searchTheme(song, shortTheme), two = analysis::searchTheme(song, shortTheme, {}, 2);
        check(one.ok() && fragmentHits(one.value()) >= 1, "version 1 finds two-note fragments of C E G in an unrelated line (control)");
        check(two.ok() && fragmentHits(two.value()) == 0, "version 2 finds no fragment of a three-note theme");
        if (two.ok()) {
            const Json j = analysis::themeSearchReportJson(two.value());
            check(j["min_fragment_notes"].asInt() == 3 && j["changes"].asArray().at(0).asString() == "MG-3845: a theme of 3 notes has no fragments (version 1: from 2 notes)",
                  "the report says that a three-note theme has no fragments: " + j["changes"].dump());
        }
    }
    // The change names what version 1 uses for the same caller, here 7 of 8 notes.
    {
        const std::vector<Note> longTheme = line(0, {60, 62, 64, 65, 67, 69, 71, 72}, std::vector<Tick>(8, kQ));
        Composition song;
        Track lead = track(1, "Lead", TrackRole::Lead);
        add(lead, longTheme);
        song.tracks = {lead};
        analysis::DevelopmentOptions caller;
        caller.minFragmentNotes = 7;
        auto r = analysis::searchTheme(song, longTheme, caller, 2);
        check(r.ok() && analysis::themeSearchReportJson(r.value(), caller)["changes"].asArray().at(0).asString() ==
                            "MG-3845: fragments need at least 7 of 8 theme notes (version 1: 7)",
              "the change entry names the caller's version 1 minimum");
    }

    // Unknown version: refused, nothing searched.
    for (const int bad : {0, 3, -1}) {
        auto r = analysis::searchTheme(p.song, theme(), {}, bad);
        check(!r.ok() && r.error().code == "development.bad_version", "version " + std::to_string(bad) + " is refused with development.bad_version");
    }

    // US3: two planted bad runs.
    int rejected = 0;
    {
        analysis::ThemeSearchReport bad = v2.value();
        analysis::ThemeSearchHit h;
        h.track = "Guitar";
        h.family = "direct";
        h.type = "fragmented";
        h.startTick = 18 * kBar;
        h.matchedNotes = 2;
        h.themeNotes = 5;
        bad.hits.push_back(h);
        const bool ok = has(oracle(bad, p), "distractor two_note_fragment");
        check(ok, "planted: a two-note fragment hit in a distractor is rejected");
        rejected += ok;
    }
    {
        analysis::ThemeSearchReport bad = v2.value();
        std::vector<analysis::ThemeSearchHit> kept;
        for (const auto& h : bad.hits)
            if (!(h.track == "Brass" && h.startTick == 20 * kBar)) kept.push_back(h);
        bad.hits = kept;
        const bool ok = has(oracle(bad, p), "missing planted direct fragment");
        check(ok, "planted: a missing planted fragment is rejected");
        rejected += ok;
    }
    if (failures) {
        std::printf("mg3845_theme_fragment_minimum_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("mg3845_theme_fragment_minimum_check: OK (v1 %zu fragment hits, v2 %zu hits, %d planted runs rejected)\n", fragmentHits(v1.value()),
                v2.value().hits.size(), rejected);
    return 0;
}
