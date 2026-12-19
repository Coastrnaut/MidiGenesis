// MG-1524: checks of the text notation files of a bundle (score.abc, score.ly), for tests/cli/export_text_notation.cmake.
//   abc FILE SONG  (SONG "-": the header only) the header has X: T: M: L: Q: K: in that order with exactly one K: before the first voice; the product's ABC
//                  reader (song import) accepts the tune; its notes equal the pitched notes of SONG on the sixteenth grid
//   ly FILE        a version line, balanced { } and << >>, and every bar of every staff adds up to its time signature
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/note_import.h"

namespace {
using namespace mg;
using Row = std::tuple<int, long long, long long>;  // pitch, start, length in sixteenths

int fail(const std::string& what) {
    std::fprintf(stderr, "notation_text_check: %s\n", what.c_str());
    return 1;
}
std::string read(const std::string& path) {
    auto r = readText(path);
    return r.ok() ? std::move(r).take() : std::string();
}
std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    std::stringstream ss(text);
    std::string line;
    while (std::getline(ss, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        out.push_back(line);
    }
    return out;
}
std::vector<Row> rows(const Composition& c, bool skipDrums) {
    std::vector<Row> out;
    const long long ppq = c.timeMap.ppq();
    for (const auto& t : c.tracks) {
        if (skipDrums && (t.channel == 9 || t.role == TrackRole::Drums || t.role == TrackRole::Percussion)) continue;
        for (const auto& n : t.notes) {
            long long s = (static_cast<long long>(n.start) * 8 + ppq) / (2 * ppq), e = (static_cast<long long>(n.end()) * 8 + ppq) / (2 * ppq);
            if (e <= s) e = s + 1;
            out.emplace_back(n.pitch, s, e - s);
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

int abc(const std::string& file, const std::string& songPath) {
    const std::string text = read(file);
    if (text.empty()) return fail("cannot read " + file);
    // Header order and exactly one K: before the first voice.
    std::string order;
    int keys = 0;
    for (const auto& l : lines(text)) {
        if (l.rfind("V:", 0) == 0) break;
        if (l.size() >= 2 && l[1] == ':' && std::string("XTMLQK").find(l[0]) != std::string::npos) order += l[0];
        if (l.rfind("K:", 0) == 0) ++keys;
    }
    if (order != "XTMLQK" || keys != 1) return fail("the header fields are " + order + " with " + std::to_string(keys) + " K: lines, expected XTMLQK and one");
    if (songPath == "-") {  // header only: the product's reader refuses metre and tempo changes inside a tune
        std::printf("notation_text_check abc: header checked\n");
        return 0;
    }
    const auto imported = mgl::importSong(text, mgl::ImportFormat::Abc);
    if (!imported.ok()) {
        std::string why;
        for (const auto& d : imported.diagnostics) why += " [" + d.code + "] " + d.message;
        return fail("the ABC reader refuses score.abc:" + why);
    }
    // The reader's ticks must sit on the sixteenth grid.
    for (const auto& t : imported.song->tracks)
        for (const auto& n : t.notes)
            if ((static_cast<long long>(n.start) * 4) % imported.song->timeMap.ppq() != 0 || (static_cast<long long>(n.duration) * 4) % imported.song->timeMap.ppq() != 0)
                return fail("a note read back is off the sixteenth grid");
    auto song = loadProject(songPath);
    if (!song.ok()) return fail("cannot load " + songPath);
    const auto want = rows(song.value(), true), got = rows(*imported.song, false);
    if (want != got) return fail("score.abc holds " + std::to_string(got.size()) + " notes that differ from the song's " + std::to_string(want.size()) + " pitched notes");
    std::printf("notation_text_check abc: %zu notes read back\n", got.size());
    return 0;
}

// Length of a LilyPond duration token ("4", "8.", "16") in sixteenths; 0 when it is not one.
long long lyLength(const std::string& d) {
    const bool dotted = !d.empty() && d.back() == '.';
    const std::string base = dotted ? d.substr(0, d.size() - 1) : d;
    long long v = base == "1" ? 16 : base == "2" ? 8 : base == "4" ? 4 : base == "8" ? 2 : base == "16" ? 1 : 0;
    return dotted ? v + v / 2 : v;
}

int ly(const std::string& file) {
    const std::string text = read(file);
    if (text.rfind("\\version \"", 0) != 0) return fail("score.ly does not start with a version line");
    int braces = 0, angles = 0;
    bool inString = false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char ch = text[i];
        if (ch == '"' && (i == 0 || text[i - 1] != '\\')) inString = !inString;
        if (inString) continue;
        if (ch == '%') {  // a comment runs to the end of the line
            while (i < text.size() && text[i] != '\n') ++i;
            continue;
        }
        braces += ch == '{' ? 1 : ch == '}' ? -1 : 0;
        if (ch == '<' && i + 1 < text.size() && text[i + 1] == '<') ++angles, ++i;
        else if (ch == '>' && i + 1 < text.size() && text[i + 1] == '>') --angles, ++i;
        if (braces < 0 || angles < 0) return fail("score.ly closes a block it did not open");
    }
    if (braces != 0 || angles != 0 || inString) return fail("score.ly has unbalanced blocks");
    // Every bar line ends one bar: its notes and rests add up to the time signature in force.
    long long barLength = 0;
    int bars = 0;
    for (const auto& l : lines(text)) {
        if (l.empty() || l.back() != '|') continue;
        std::stringstream ss(l.substr(0, l.size() - 1));
        std::string tok;
        long long sum = 0;
        while (ss >> tok) {
            if (tok == "\\time") {
                std::string sig;
                ss >> sig;
                const auto slash = sig.find('/');
                if (slash == std::string::npos) return fail("bad time signature " + sig);
                barLength = std::stoll(sig.substr(0, slash)) * 16 / std::stoll(sig.substr(slash + 1));
                continue;
            }
            if (tok == "\\tempo") {
                std::string unit, eq, bpm;
                ss >> unit >> eq >> bpm;
                continue;
            }
            if (!tok.empty() && tok.back() == '~') tok.pop_back();
            std::size_t i = 0;
            if (tok[0] == 'r') {
                i = 1;
            } else if (tok[0] >= 'a' && tok[0] <= 'g') {
                i = 1;
                if (tok.compare(i, 2, "is") == 0) i += 2;
                while (i < tok.size() && (tok[i] == '\'' || tok[i] == ',')) ++i;
            } else {
                return fail("unknown token '" + tok + "' in a bar");
            }
            const long long len = lyLength(tok.substr(i));
            if (len == 0) return fail("bad duration in '" + tok + "'");
            sum += len;
        }
        if (barLength == 0 || sum != barLength) return fail("bar " + std::to_string(bars + 1) + " holds " + std::to_string(sum) + " sixteenths, the time signature " + std::to_string(barLength));
        ++bars;
    }
    if (bars == 0) return fail("score.ly has no bars");
    std::printf("notation_text_check ly: %d bars add up\n", bars);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(notation_text_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (mode == "abc" && argc == 4) failed = abc(argv[2], argv[3]);
    else if (mode == "ly" && argc == 3) failed = ly(argv[2]);
    if (failed == 0) std::printf("notation_text_check %s: OK\n", mode.c_str());
    return failed;
}
