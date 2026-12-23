// MG-4182 AC-2, damage check: whole made-up songs are cut in two at fixed places, 1 to 40 characters are removed or
// repeated at the cut, and the two parts are joined as the factory joins a continued reply. The MIDI of the joined text is
// compared with the MIDI of the whole song. Prints how many cuts are taken right, held, and taken with a wrong MIDI, for each
// kind of line. A wrong MIDI whose only difference is the song's title is counted on its own. Fixed seed; no program is started, nothing is sent. The songs are written for the tests, none is a real song.
// Usage: factory_seam_damage_check FIXTURE_DIR
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"

namespace {
using namespace mg::ai::factory;

struct Song {
    std::string name, dialect, text;
};
struct Count {
    int right = 0, held = 0, title = 0, wrong = 0;  // title: only the title differs; wrong: anything else in the MIDI
    bool operator==(const Count& o) const { return right == o.right && held == o.held && title == o.title && wrong == o.wrong; }
    void add(const Count& o) { right += o.right, held += o.held, title += o.title, wrong += o.wrong; }
};

// Bars that are numbered, comments and chord lines between the notes: the small fixtures have none of these.
const char* const kBarSong = R"(SONG "Damage Check"
CHART 2
TEMPO 96
METRE 4/4
KEY A B C# D E F# G
SOUND CLAV 7
SOUND BASS 33

# the tune, four bars
PAT tune LEAD
BARS 4
BAR 1
M @90 A4 4 C#5 4 E5 8
BAR 2
M @88 D5 4 C#5 4 B4 8
BAR 3
M @92 E5 2 D5 2 C#5 4 A4 8
BAR 4
M @84 B4 4 A4 12

# two bars of bass and drums
PAT low BASS len=0.9
BARS 2
BAR 1
G x... x.x. x... x... : A1 A1 E2 A1 A1
BAR 2
G x... ..x. x... x.x. : D2 D2 E2 E2 G1

PAT comp CLAV len=0.5
G .x.. .x.. .x.x .x.. : [A3 C#4 E4]

PAT kit KIT
BARS 2
BAR 1
kick  x... ..x. x... ....
snare .... x... .... x...
hat   x.x. x.x. x.x. x.x.
BAR 2
kick  x..x .... x.x. ....
snare .... x... .... x..x
hat   x.x. x.x. x.x. x.xx

SECTION "One" bars=4
CHORDS 1-2 A7
CHORDS 3 D7
CHORDS 4 A7
# all four parts
1-4 tune, low, comp, kit

SECTION "Two" bars=4
CHORDS 1-4 D7
1-4 low, comp, kit
3 tune

END OF SONG
)";

std::string kindOf(const std::string& line) {
    static const std::set<std::string> header{"CHART", "SONG", "TEMPO", "METRE", "KEY", "SWING", "SOUND", "LAYER"};
    static const std::set<std::string> drums{"kick", "snare", "hat", "crash"};
    const std::string word = line.substr(0, line.find(' '));
    if (word.empty()) return "blank";
    if (word[0] == '#') return "comment";
    if (word == "M" || word == "G") return "note line";
    if (word == "CHORDS") return "chord line";
    if (drums.count(word)) return "drum grid";
    return header.count(word) ? "header" : "other";  // other: PAT, BAR, BARS, SECTION, END and the lines that place patterns
}

std::string shown(std::string s) {
    for (char& c : s)
        if (c == '\n') c = '/';
    return s;
}

// The same song under a fixed title.
std::string untitled(std::string text) {
    const std::size_t at = text.rfind("SONG ", 0) == 0 ? 0 : text.find("\nSONG ") + 1;
    return text.replace(at, std::min(text.find('\n', at), text.size()) - at, "SONG \"x\"");
}

using Table = std::map<std::string, Count>;  // "<place>, <damage>, <kind of line>"

// The counts of this version of the join rule. A change of the rule changes them: read the printed table, above all the
// last column, and only then write the new numbers here.
const Table kExpected = {
    {"inside, no damage, chord line", {21, 0, 0, 0}},
    {"inside, no damage, comment", {55, 0, 0, 0}},
    {"inside, no damage, drum grid", {74, 0, 0, 0}},
    {"inside, no damage, header", {126, 19, 0, 0}},
    {"inside, no damage, note line", {108, 8, 0, 0}},
    {"inside, no damage, other", {303, 2, 0, 0}},
    {"inside, removed, chord line", {0, 126, 0, 0}},
    {"inside, removed, comment", {288, 26, 0, 3}},
    {"inside, removed, drum grid", {41, 263, 0, 140}},
    {"inside, removed, header", {6, 588, 79, 180}},
    {"inside, removed, note line", {13, 655, 0, 28}},
    {"inside, removed, other", {15, 1754, 0, 61}},
    {"inside, repeated, chord line", {1, 125, 0, 0}},
    {"inside, repeated, comment", {310, 6, 0, 1}},
    {"inside, repeated, drum grid", {46, 360, 0, 38}},
    {"inside, repeated, header", {135, 593, 81, 44}},
    {"inside, repeated, note line", {67, 625, 0, 4}},
    {"inside, repeated, other", {96, 1691, 0, 43}},
    {"PAT line again, BAR 1 lost, PAT line", {0, 9, 0, 0}},
    {"PAT line again, no damage, PAT line", {69, 21, 0, 0}},
    {"line end, BAR 1 lost, PAT line", {0, 3, 0, 0}},
    {"line end, break lost, chord line", {3, 3, 0, 0}},
    {"line end, break lost, comment", {13, 1, 0, 0}},
    {"line end, break lost, drum grid", {19, 0, 0, 0}},
    {"line end, break lost, header", {31, 9, 0, 0}},
    {"line end, break lost, note line", {30, 0, 0, 0}},
    {"line end, break lost, other", {65, 13, 0, 0}},
    {"line end, no damage, chord line", {12, 0, 0, 0}},
    {"line end, no damage, comment", {28, 0, 0, 0}},
    {"line end, no damage, drum grid", {38, 0, 0, 0}},
    {"line end, no damage, header", {80, 0, 0, 0}},
    {"line end, no damage, note line", {60, 0, 0, 0}},
    {"line end, no damage, other", {154, 2, 0, 0}},
    {"line end, removed, chord line", {9, 26, 0, 1}},
    {"line end, removed, comment", {77, 7, 0, 0}},
    {"line end, removed, drum grid", {45, 14, 0, 55}},
    {"line end, removed, header", {47, 126, 5, 58}},
    {"line end, removed, note line", {30, 146, 0, 4}},
    {"line end, removed, other", {65, 371, 0, 32}},
    {"line end, repeated, chord line", {6, 30, 0, 0}},
    {"line end, repeated, comment", {14, 70, 0, 0}},
    {"line end, repeated, drum grid", {24, 90, 0, 0}},
    {"line end, repeated, header", {78, 158, 0, 0}},
    {"line end, repeated, note line", {33, 147, 0, 0}},
    {"line end, repeated, other", {88, 410, 0, 5}},
};
}  // namespace

MG_TEST_MAIN_ARGS(factory_seam_damage_check, int argc, char** argv) {
    if (argc != 2) {
        std::printf("usage: factory_seam_damage_check FIXTURE_DIR\n");
        return 2;
    }
    int failures = 0;
    std::vector<Song> songs{{"bars", "funk", kBarSong}};
    const std::pair<const char*, const char*> files[] = {
        {"ai_verbs/funk-small.mgchart", "funk"},   {"ai_verbs/industrial-small.mgchart", "industrial"},
        {"target/v1.mgchart", "funk"},             {"target/gate-matching/v1.mgchart", "funk"},
        {"chart/identity/parent.mgchart", "funk"}, {"chart/unknown/offbeat.mgchart", "funk"}};
    for (const auto& [file, dialect] : files) {
        auto text = mg::platform::readLimited(mg::pathFromUtf8(argv[1]) / file, std::size_t{1} << 20);
        std::string t = text.ok() ? text.value() : std::string();
        t.erase(std::remove(t.begin(), t.end(), '\r'), t.end());
        songs.push_back({file, dialect, t});
    }

    const int lengths[] = {1, 2, 4, 9, 20, 40};
    std::mt19937 random(4182);
    Table table;
    std::map<std::string, std::string> example;  // the first wrong one of each row
    std::map<int, Count> byLength;               // damaged cuts inside a line
    Count numbers;                               // taken, marked "number at the seam"
    int cuts = 0;

    for (const Song& song : songs) {
        const std::string& whole = song.text;
        const auto truth = chartMidi(whole, song.dialect), truthUntitled = chartMidi(untitled(whole), song.dialect);
        if (!truth) {
            std::printf("FAIL %s: the whole song gives no MIDI\n", song.name.c_str());
            ++failures;
            continue;
        }
        const auto one = [&](const std::string& a, const std::string& b, const std::string& row, int length) {
            if (a.find_first_not_of(" \n") == std::string::npos || b.find_first_not_of(" \n") == std::string::npos) return;
            std::vector<StreamReply> replies(2);
            replies[0].text = a;
            replies[1].text = b;
            const Join j = joinContinued(replies, song.dialect);
            const bool taken = j.resolved && (!j.joined || joinedChartProblem(j, song.dialect).empty());  // as the runner does it
            const bool right = taken && chartMidi(j.text, song.dialect) == truth;
            const bool title = taken && !right && chartMidi(untitled(j.text), song.dialect) == truthUntitled;
            const auto add = [&](Count& c) { ++(right ? c.right : title ? c.title : taken ? c.wrong : c.held); };
            add(table[row]);
            if (length > 0 && row.find(", comment") == std::string::npos) add(byLength[length]);
            for (const auto& s : j.seams)
                if (taken && s.reason.find("number at the seam") != std::string::npos) add(numbers);
            if (taken && !right && !title && !example.count(row))
                example[row] = song.name + ": " + shown(a.substr(a.size() > 40 ? a.size() - 40 : 0)) + " <<SEAM>> " + shown(b.substr(0, 40));
            ++cuts;
        };
        const auto damaged = [&](std::size_t at, const std::string& place, const std::string& kind) {
            const std::string a = whole.substr(0, at), b = whole.substr(at);
            for (const int n : lengths) {
                const auto size = static_cast<std::size_t>(n);
                if (size >= a.size()) break;
                const int length = place == "inside" ? n : 0;
                one(a.substr(0, a.size() - size), b, place + ", removed, " + kind, length);
                one(a, a.substr(a.size() - size) + b, place + ", repeated, " + kind, length);
            }
        };
        for (std::size_t start = 0; start < whole.size();) {
            const std::size_t end = std::min(whole.find('\n', start), whole.size());
            const std::string line = whole.substr(start, end - start), kind = kindOf(line);
            if (!line.empty()) {
                std::set<std::size_t> places;
                for (const std::size_t p : {line.size() / 4, line.size() / 2, line.size() - 1,
                                            1 + static_cast<std::size_t>(random()) % line.size()})
                    if (p > 0 && p < line.size()) places.insert(start + p);
                for (const std::size_t at : places) {
                    one(whole.substr(0, at), whole.substr(at), "inside, no damage, " + kind, 0);
                    damaged(at, "inside", kind);
                }
                if (end < whole.size()) {
                    one(whole.substr(0, end + 1), whole.substr(end + 1), "line end, no damage, " + kind, 0);
                    one(whole.substr(0, end), whole.substr(end), "line end, no damage, " + kind, 0);
                    one(whole.substr(0, end), whole.substr(end + 1), "line end, break lost, " + kind, 0);
                    damaged(end + 1, "line end", kind);
                }
            }
            start = end + 1;
        }
        // MG-4250: the first bar of a part is lost and the cut falls right after its PAT line. Only the PAT line on the seam shows it;
        // planted: that line is forgotten.
        for (std::size_t pat = whole.find("\nPAT "); pat != std::string::npos; pat = whole.find("\nPAT ", pat + 1)) {
            const std::size_t end = whole.find('\n', pat + 1), part = std::min(whole.find("\n\n", end), whole.size());
            const std::size_t first = whole.find("\nBAR 1\n", end), second = whole.find("\nBAR 2\n", end);
            const bool barOne = first < second && second < part;
            if (barOne) one(whole.substr(0, end), whole.substr(second), "line end, BAR 1 lost, PAT line", 0);
            // The next reply writes the PAT line again; the first text ends behind the line, behind its line break, or one character earlier.
            const std::string line = whole.substr(pat + 1, end - pat);
            for (const std::size_t stop : {end + 1, end, end - 1}) {
                one(whole.substr(0, stop), line + whole.substr(end + 1), "PAT line again, no damage, PAT line", 0);
                if (barOne) one(whole.substr(0, stop), line + whole.substr(second + 1), "PAT line again, BAR 1 lost, PAT line", 0);
            }
        }
    }

    const auto print = [](const std::string& name, const Count& c) {  // the share is of the cuts that were taken
        const int taken = c.right + c.title + c.wrong;
        std::printf("%-38s %7d %7d %7d %7d %8.1f%%\n", name.c_str(), c.right, c.held, c.title, c.wrong, taken == 0 ? 0.0 : 100.0 * c.wrong / taken);
    };
    std::printf("%-38s %7s %7s %7s %7s %9s\n", "place, damage, kind of line", "right", "held", "title", "WRONG", "% wrong");
    std::map<std::string, Count> sums;
    for (const auto& [row, c] : table) {
        print(row, c);
        const bool comment = row.find(", comment") != std::string::npos;  // a cut in a comment harms the song only when the damage reaches the next line
        sums[row.substr(0, row.rfind(',')) + (comment ? " (comments)" : "")].add(c);
    }
    std::printf("\n");
    for (const auto& [row, c] : sums) print("ALL " + row, c);
    std::printf("\ninside a line, by the number of characters removed or repeated (comments left out)\n");
    for (const auto& [n, c] : byLength) print(std::to_string(n), c);
    std::printf("\n");
    print("marked: number at the seam", numbers);
    std::printf("\nthe first wrong one of each row\n");
    for (const auto& [row, text] : example) std::printf("  %s\n    %s\n", row.c_str(), text.c_str());

    // MG-4208: BAR 3 written twice at the cut with BAR 2 lost before it. Held only by the count of the bars before the two
    // lines; the table above never reaches that count, so the planted fault "bar count not asked"
    // (MidiGenesis-tmp/spec-handover/planted-4250-count.patch) left it unchanged. The cut is inside the second BAR line.
    {
        const std::string whole = kBarSong, lost = "BAR 2\nM @88 D5 4 C#5 4 B4 8\n";
        const std::size_t two = whole.find(lost), three = whole.find("BAR 3\n");
        std::vector<StreamReply> replies(2);
        replies[0].text = whole.substr(0, two) + whole.substr(two + lost.size(), three + 6 - two - lost.size()) + "BAR ";
        replies[1].text = whole.substr(three + 4);
        const Join j = joinContinued(replies, "funk");
        const bool taken = j.resolved && (!j.joined || joinedChartProblem(j, "funk").empty());
        if (taken || j.unresolvedNote.find("stands twice at the seam, after 1 bar") == std::string::npos) {
            std::printf("FAIL BAR 3 twice with BAR 2 lost before it: %s\n", taken ? "taken" : j.unresolvedNote.c_str());
            ++failures;
        }
    }

    for (const auto& [row, c] : table)
        if ((row.find("no damage") != std::string::npos || row.find("break lost") != std::string::npos) && c.title + c.wrong > 0) {
            std::printf("FAIL %s: nothing of the song is lost, but %d are taken with a wrong MIDI\n", row.c_str(), c.title + c.wrong);
            ++failures;
        }
    if (table != kExpected) {
        std::printf("FAIL the counts are not the ones this test holds; found:\n");
        for (const auto& [row, c] : table) std::printf("    {\"%s\", {%d, %d, %d, %d}},\n", row.c_str(), c.right, c.held, c.title, c.wrong);
        ++failures;
    }
    if (failures == 0) std::printf("factory_seam_damage_check: OK (%d cuts)\n", cuts);
    return failures == 0 ? 0 : 1;
}
