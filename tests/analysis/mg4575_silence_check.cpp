// MG-4575: a chart is warned about exactly the silences that hold its song later (analysis/song_silence.h). Every chart is made up.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/factory_judge.h"
#include "midigenesis/analysis/song_silence.h"

using namespace mg;
namespace fj = mg::analysis::factory;

#define SC_CHECK(x) do { if (!(x)) { std::printf("mg4575_silence_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct Song {
    std::string name, text;
    int warnings = 0;       // how many silences are named
    std::string bars = {};  // the words for the first one's bars
};
// LEAD plays whole bars in the bars that `uses` names; at tempo 120 a bar of 4/4 lasts 2 seconds. Where a tick counts, TAKE notes
// are used, which the random shift of a lane leaves alone.
std::string song(const std::string& uses, int bars, const std::string& extra = {}, const std::string& tempo = "120") {
    return "SONG \"made up\"\n" + extra + "TEMPO " + tempo + "\nMETRE 4/4\nKEY C D E F G A B\nPAT a LEAD\nN 1:16:A4:90\nPAT s LEAD\nN 1:4:A4:90\n"
           "PAT t LEAD\nN 9:8:A4:90\nSECTION \"A\" bars=" + std::to_string(bars) + "\n" +
           uses + "END OF SONG\n";
}

int silenceAsJudge() {
    const std::string stop = "# the band stops here\n";
    const std::vector<Song> songs = {
        {"bars 1 and 4", song("1 a\n4 a\n", 4), 1, "song bars 2 to 3"},
        {"the same, planned", song("1 a\n4 a\n", 4, stop, "130"), 0},
        {"over 4 seconds, planned", song("1 a\n5 a\n", 5, stop), 1, "song bars 2 to 4"},
        {"2 seconds", song("TAKE LEAD 0 1920 69 90 3840 960 69 90\n", 3), 0},
        {"one tick more", song("TAKE LEAD 0 1920 69 90 3841 960 69 90\n", 3), 1, "song bar 2"},
        {"4 seconds, planned", song("TAKE LEAD 0 1920 69 90 5760 960 69 90\n", 4, stop), 0},
        {"one tick more, planned", song("TAKE LEAD 0 1920 69 90 5761 960 69 90\n", 4, stop), 1, "song bars 2 to 3"},
        {"12 ticks of bar 1 and of bar 4", song("TAKE LEAD 0 1908 69 90 5772 960 69 90\n", 4), 1, "song bars 2 to 3"},
        {"13 ticks", song("TAKE LEAD 0 1907 69 90 5773 960 69 90\n", 4), 1, "song bars 1 to 4"},
        {"before the first note", song("3 a\n", 3), 1, "song bars 1 to 2"},
        {"before the first note, 2 seconds", song("TAKE LEAD 1920 960 69 90\n", 2), 0},
        {"after the last note", song("1 a\n", 4), 0},
        {"a note that rings", song("1 a\n4 a\n", 4).replace(song("1 a\n4 a\n", 4).find("1:16:"), 5, "1:48:"), 0},
        {"two silences", song("1 a\n4 a\n7 a\n", 7), 2, "song bars 2 to 3"},
        {"inside one bar of a slow song", song("1 s\n2 a\n", 2, "", "40"), 1, "song bar 1"},
        {"over a bar line", song("1 s\n2 t\n", 2, "", "80"), 1, "song bars 1 to 2"},
        {"a tempo change", song("TEMPO 2 60\n1 a\n3 a\n", 3), 1, "song bar 2"},
    };
    int named = 0;
    for (const auto& s : songs) {
        const auto built = chart::compileChart(s.text, chart::Dialect::Funk);
        SC_CHECK(built.ok());
        for (const auto& p : built.value().doc.problems)
            if (p.severity == chart::Severity::Error) {
                std::printf("%s: %s\n", s.name.c_str(), p.text().c_str());
                return 1;
            }
        const auto warnings = analysis::songWarnings(built.value().song, built.value().doc);
        const auto judgement = fj::judgeSong(fj::songViewFromChart(built.value().song, built.value().doc), fj::profileFor(chart::Dialect::Funk));
        std::string verdict;
        for (const auto& g : judgement.guards)
            if (g.code == "factory.judge.silence") verdict = g.verdict;
        std::printf("%s: %zu named, the judge says %s\n", s.name.c_str(), warnings.size(), verdict.c_str());
        for (const auto& w : warnings) std::printf("  %s\n", chart::warningLine(w).c_str());
        SC_CHECK(static_cast<int>(warnings.size()) == s.warnings);
        SC_CHECK((verdict == "hold") == !warnings.empty());
        for (const auto& w : warnings) SC_CHECK(w.code == "chart.song.silence" && w.place.lane == "ALL" && w.place.places == 1 && w.place.line == 0);
        if (!warnings.empty()) SC_CHECK(warnings[0].where == s.bars + ", section \"A\"");
        named += static_cast<int>(warnings.size());
    }
    SC_CHECK(named == 12);
    // A pickup, a change of metre and two sections of one name around two empty bars.
    const std::string verse = "SECTION \"V\" bars=2\nMETRE 2 3/4\n1 a\n2 t\n";
    const auto built = chart::compileChart("SONG \"made up\"\nTEMPO 120\nMETRE 4/4\nKEY C D E F G A B\nPAT a LEAD\nN 1:16:A4:90\nPAT q LEAD metre=1/4\nN 1:4:A4:90\n"
                                           "PAT t LEAD metre=3/4\nN 1:12:A4:90\nSECTION \"P\" bars=1 metre=1/4\n1 q\n" + verse + "SECTION \"S\" bars=2\n" + verse + "END OF SONG\n",
                                           chart::Dialect::Funk);
    SC_CHECK(built.ok());
    const auto warnings = analysis::songWarnings(built.value().song, built.value().doc);
    for (const auto& w : warnings) std::printf("  %s\n", chart::warningLine(w).c_str());
    SC_CHECK(warnings.size() == 1 && warnings[0].where == "song bars 4 to 5, section \"S\"" && warnings[0].place.bar == 1 && warnings[0].place.songBar == 4);
    for (const auto& g : fj::judgeSong(fj::songViewFromChart(built.value().song, built.value().doc), fj::profileFor(chart::Dialect::Funk)).guards)
        if (g.code == "factory.judge.silence") SC_CHECK(g.verdict == "hold");
    return 0;
}

// The rule itself, on ticks: 960 ticks are a second.
int rule() {
    const auto seconds = [](long long tick) { return static_cast<double>(tick) / 960.0; };
    const auto count = [&](std::vector<analysis::SoundSpan> notes, const std::vector<std::string>& comments = {}) {
        const auto found = analysis::longSilences(std::move(notes), seconds, comments);
        int held = 0;
        for (const auto& s : found) held += s.planned ? 0 : 1;
        return std::pair{static_cast<int>(found.size()), held};
    };
    using Pair = std::pair<int, int>;
    SC_CHECK(count({{0, 100}, {2020, 2100}}) == Pair(0, 0));  // 1920 ticks: 2 seconds, and one tick more
    SC_CHECK(count({{0, 100}, {2021, 2100}}) == Pair(1, 1));
    SC_CHECK(count({{0, 100}, {0, 200}, {2121, 2200}}) == Pair(1, 1) && count({{0, 200}, {50, 100}, {2120, 2200}}) == Pair(0, 0));  // the longest note counts
    const std::vector<std::string> plan = {"# Rest before the last chorus"};
    SC_CHECK(count({{0, 100}, {3940, 4000}}, plan) == Pair(1, 0) && count({{0, 100}, {3941, 4000}}, plan) == Pair(1, 1));  // 4 seconds, and one tick more
    SC_CHECK(count({{0, 100}, {3940, 4000}}, {"# interest"}) == Pair(1, 1) && count({{0, 100}, {3940, 4000}}, {"# SILENCE"}) == Pair(1, 0));  // whole words, and silen...
    SC_CHECK(count({{1921, 2000}}) == Pair(1, 1) && count({{1920, 2000}}) == Pair(0, 0) && count({}) == Pair(0, 0));
    // A bar that the silence touches for 12 ticks is not named, one for 13 is.
    const auto built = chart::compileChart(song("1-4 a\n", 4), chart::Dialect::Funk);
    SC_CHECK(built.ok());
    const chart::ChartBars bars(built.value().doc);
    SC_CHECK(bars.touched(1920 - 12, 3840 + 12) == Pair(2, 2) && bars.touched(1920 - 13, 3840 + 13) == Pair(1, 3));
    SC_CHECK(bars.touched(0, 1920) == Pair(1, 1) && bars.bar(3).songBar == 3 && bars.bar(5).songBar == 0);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4575_silence_check, int argc, char** argv) {
    (void)argc, (void)argv;
    if (rule() != 0 || silenceAsJudge() != 0) return 1;
    std::printf("mg4575_silence_check: OK\n");
    return 0;
}
