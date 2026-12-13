// MG-2246 core.musicxml_chord_symbols: the song's chords in the MusicXML score, read back from the score text. The notes of
// every chord quality are worked out here from the MusicXML meaning of kind and degree and compared with the quality.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/export/package.h"
#include "midigenesis/theory/theory.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

ChordEvent chord(Tick start, Tick length, const std::string& symbol, int root, int bass = -1) {
    ChordEvent e;
    e.start = start;
    e.duration = length;
    e.symbol = symbol;
    e.root = root;
    e.bass = bass;
    return e;
}
Composition song(TrackRole role, std::vector<ChordEvent> chords) {
    Composition c;
    c.title = "chords";
    c.timeMap.setTempoMicros(0, 500000);
    c.sections = {{"a", "a", 0, 2, 0.5, 0.5, false}};
    for (int i = 0; i < 2; ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = i ? "Second" : "First";
        t.role = role;
        t.channel = i;
        t.notes.push_back({c.allocateId(), 0, 1920, 60, 90});
        t.notes.push_back({c.allocateId(), 1920, 960, 62, 90});
        c.tracks.push_back(t);
    }
    c.chords = std::move(chords);
    return c;
}
std::string inside(const std::string& s, const std::string& tag) {
    const auto i = s.find("<" + tag + ">");
    return i == std::string::npos ? std::string() : s.substr(i + tag.size() + 2, s.find("</" + tag + ">", i) - i - tag.size() - 2);
}
std::vector<std::string> blocks(const std::string& s, const std::string& from, const std::string& to) {
    std::vector<std::string> out;
    for (std::size_t p = s.find(from); p != std::string::npos; p = s.find(from, p + 1)) out.push_back(s.substr(p, s.find(to, p) - p));
    return out;
}
std::string kindOf(const std::string& h) {
    const auto i = h.find("<kind");
    const auto j = h.find('>', i);
    return h.substr(j + 1, h.find('<', j) - j - 1);
}
std::string textOf(const std::string& h) {
    const auto i = h.find("<kind text=\"") + 12;
    return h.substr(i, h.find('"', i) - i);
}
// Notes above the root by scale step; a kind without the step has no entry.
std::map<int, int> kindSteps(const std::string& kind) {
    static const std::map<std::string, std::map<int, int>> k = {
        {"major", {{3, 4}, {5, 7}}}, {"minor", {{3, 3}, {5, 7}}}, {"diminished", {{3, 3}, {5, 6}}}, {"augmented", {{3, 4}, {5, 8}}},
        {"suspended-second", {{2, 2}, {5, 7}}}, {"suspended-fourth", {{4, 5}, {5, 7}}}, {"power", {{5, 7}}},
        {"major-sixth", {{3, 4}, {5, 7}, {6, 9}}}, {"minor-sixth", {{3, 3}, {5, 7}, {6, 9}}},
        {"dominant", {{3, 4}, {5, 7}, {7, 10}}}, {"major-seventh", {{3, 4}, {5, 7}, {7, 11}}}, {"minor-seventh", {{3, 3}, {5, 7}, {7, 10}}},
        {"half-diminished", {{3, 3}, {5, 6}, {7, 10}}}, {"diminished-seventh", {{3, 3}, {5, 6}, {7, 9}}}, {"major-minor", {{3, 3}, {5, 7}, {7, 11}}},
        {"augmented-seventh", {{3, 4}, {5, 8}, {7, 10}}},
        {"dominant-ninth", {{3, 4}, {5, 7}, {7, 10}, {9, 14}}}, {"major-ninth", {{3, 4}, {5, 7}, {7, 11}, {9, 14}}}, {"minor-ninth", {{3, 3}, {5, 7}, {7, 10}, {9, 14}}},
        {"dominant-11th", {{3, 4}, {5, 7}, {7, 10}, {9, 14}, {11, 17}}}, {"minor-11th", {{3, 3}, {5, 7}, {7, 10}, {9, 14}, {11, 17}}},
        {"dominant-13th", {{3, 4}, {5, 7}, {7, 10}, {9, 14}, {11, 17}, {13, 21}}}, {"major-13th", {{3, 4}, {5, 7}, {7, 11}, {9, 14}, {11, 17}, {13, 21}}},
        {"minor-13th", {{3, 3}, {5, 7}, {7, 10}, {9, 14}, {11, 17}, {13, 21}}}};
    const auto it = k.find(kind);
    return it == k.end() ? std::map<int, int>{} : it->second;
}
std::set<int> notesOf(const std::string& h) {
    static const std::map<int, int> dominant = {{3, 4}, {5, 7}, {7, 10}, {9, 14}, {11, 17}, {13, 21}};  // an added degree counts from here
    auto steps = kindSteps(kindOf(h));
    for (const auto& d : blocks(h, "<degree ", "</degree>")) {
        const int value = std::stoi(inside(d, "degree-value")), alter = std::stoi(inside(d, "degree-alter"));
        const std::string type = inside(d, "degree-type");
        if (type == "subtract") steps.erase(value);
        else if (type == "alter") steps[value] += alter;
        else steps[value] = dominant.at(value) + alter;
    }
    std::set<int> out = {0};
    for (const auto& [step, interval] : steps) out.insert(interval);
    return out;
}
Result<exporter::MusicXmlReport> score(const Composition& c) { return exporter::toMusicXml(c, nullptr, {true}); }
}  // namespace

MG_TEST_MAIN(musicxml_chord_symbols_check) {
    // The acceptance example: root, kind, bass and beat; all in the first part.
    const Composition c = song(TrackRole::Piano, {chord(0, 480, "C", 0), chord(480, 480, "Am7", 9), chord(1200, 720, "F/A", 5, 9), chord(1920, 960, "G7", 7)});
    const auto r = score(c);
    CHECK(r.ok() && exporter::checkMusicXmlStructure(r.value().xml).empty());
    const std::string& xml = r.value().xml;
    const auto h = blocks(xml, "<harmony>", "</harmony>");
    CHECK(h.size() == 4 && blocks(xml.substr(xml.find("<part id=\"P2\">")), "<harmony>", "</harmony>").empty());
    const std::vector<std::string> roots = {"C", "A", "F", "G"}, kinds = {"major", "minor-seventh", "major", "dominant"}, texts = {"", "m7", "", "7"};
    const std::vector<std::string> offsets = {"", "480", "1200", ""}, basses = {"", "", "A", ""};
    for (std::size_t i = 0; i < 4; ++i) {
        CHECK(inside(h[i], "root-step") == roots[i] && kindOf(h[i]) == kinds[i] && textOf(h[i]) == texts[i]);
        CHECK(inside(h[i], "offset") == offsets[i] && inside(h[i], "bass-step") == basses[i]);
    }
    const auto second = xml.find("<measure number=\"2\">");
    CHECK(second != std::string::npos && xml.find("<root-step>G<") > second && xml.find("<root-step>F<") < second);

    // Every quality of the theory library: the same notes, and its own text.
    std::set<std::string> seen;
    for (const auto& q : theory::chordQualities()) {
        const auto one = score(song(TrackRole::Piano, {chord(0, 1920, "Bb" + q.symbol, 10)}));
        CHECK(one.ok());
        const auto b = blocks(one.value().xml, "<harmony>", "</harmony>");
        CHECK(b.size() == 1);
        const std::set<int> want(q.intervals.begin(), q.intervals.end());
        if (notesOf(b[0]) != want || kindOf(b[0]) == "other" || textOf(b[0]) != q.symbol) {
            std::fprintf(stderr, "quality '%s': %s\n", q.symbol.c_str(), b[0].c_str());
            return 1;
        }
        CHECK(inside(b[0], "root-step") == "B" && inside(b[0], "root-alter") == "-1");
        seen.insert(b[0]);
    }
    CHECK(seen.size() == theory::chordQualities().size());

    // An unknown text is kept; a text that names another root gives way to the stored root; two chords on one beat stay in order.
    const auto odd = score(song(TrackRole::Piano, {chord(960, 480, "G7alt<&", 7), chord(960, 480, "Dm", 4), chord(0, 480, "", 1)}));
    CHECK(odd.ok());
    const auto o = blocks(odd.value().xml, "<harmony>", "</harmony>");
    CHECK(o.size() == 3 && inside(o[0], "root-step") == "C" && inside(o[0], "root-alter") == "1" && kindOf(o[0]) == "other");
    CHECK(inside(o[1], "root-step") == "G" && kindOf(o[1]) == "other" && textOf(o[1]) == "7alt&lt;&amp;");
    CHECK(inside(o[2], "root-step") == "E" && kindOf(o[2]) == "minor" && textOf(o[2]) == "Dm");

    // Too late, or of no length: left out and listed.
    const auto late = score(song(TrackRole::Piano, {chord(0, 0, "C", 0), chord(3840, 480, "F", 5), chord(480, 480, "G", 7)}));
    CHECK(late.ok() && blocks(late.value().xml, "<harmony>", "</harmony>").size() == 1);
    int listed = 0;
    for (const auto& d : late.value().drops) listed += d.kind == "chord_symbol" && d.disposition == "dropped" ? 1 : 0;
    CHECK(listed == 2);

    // A song of drum tracks: the symbols stand in the first part.
    const auto drums = score(song(TrackRole::Drums, {chord(0, 1920, "C", 0)}));
    CHECK(drums.ok() && blocks(drums.value().xml, "<harmony>", "</harmony>").size() == 1);

    // Drums first, then a melody: the symbols stand in the melody's part, at the same beats.
    Composition drumsFirst = c;
    drumsFirst.tracks[0].role = TrackRole::Drums;
    const auto melody = score(drumsFirst);
    CHECK(melody.ok());
    const std::string& two = melody.value().xml;
    CHECK(blocks(two.substr(0, two.find("<part id=\"P2\">")), "<harmony>", "</harmony>").empty());
    CHECK(blocks(two.substr(two.find("<part id=\"P2\">")), "<harmony>", "</harmony>") == h);

    // Off by default, and nothing else changes: without the symbols the score is the usual one.
    const auto plain = exporter::toMusicXml(c);
    CHECK(plain.ok() && plain.value().xml.find("<harmony>") == std::string::npos);
    std::string rest = xml;
    for (std::size_t p; (p = rest.find("<harmony>")) != std::string::npos;) rest.erase(p, rest.find("</harmony>\n", p) + 11 - p);
    CHECK(rest == plain.value().xml);
    Composition none = c;
    none.chords.clear();
    CHECK(score(none).value().xml == exporter::toMusicXml(none).value().xml);
    std::printf("musicxml_chord_symbols_check: OK\n");
    return 0;
}
