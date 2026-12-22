// MG-2320 (extends MG-102, CTest backlog.r8_047.ac01..ac04): proof of the MusicXML export, part 2 of 2. Qt-free, mg_core.
//   ac1  the score's identification block carries the AI provenance mark when asked, and none otherwise (MG-1225)
//   ac2  the package's score.musicxml carries the mark there too, and reading it back gives the same text
//   ac3  velocities are written as dynamics marks; the report says changed, never dropped (MG-1266)
//   ac4  stored chords are written as chord symbols with the option and read back at their places (MG-2246)
// Usage: mg_core_tests mg2320_musicxml_part2_check ac1|ac2|ac3|ac4
#include "mg_temp_dir.h"
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/export/package.h"

namespace {
namespace fs = std::filesystem;
using namespace mg;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
std::size_t count(const std::string& hay, const std::string& needle) {
    std::size_t n = 0;
    for (std::size_t p = hay.find(needle); p != std::string::npos; p = hay.find(needle, p + needle.size())) ++n;
    return n;
}
std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}
std::string identification(const std::string& xml) {
    const auto a = xml.find("<identification>"), b = xml.find("</identification>");
    return a == std::string::npos || b == std::string::npos ? std::string() : xml.substr(a, b - a);
}

Composition song(std::vector<int> velocities) {
    Composition c;
    c.title = "proof";
    c.timeMap.setTempo(0, 100);
    c.key = {0, "major"};
    c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    t.role = TrackRole::Piano;
    for (std::size_t i = 0; i < velocities.size(); ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = static_cast<Tick>(i) * 480;
        n.duration = 420;
        n.pitch = 60 + static_cast<int>(i);
        n.velocity = velocities[i];
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
exporter::AiProvenanceMark mark() {
    exporter::AiProvenanceMark m;
    m.models = {"model-a"};
    m.roles = {"composer"};
    m.appVersion = "test";
    m.revisionToken = "rev-1";
    return m;
}
const std::string kField = "<miscellaneous-field name=\"midigenesis-ai-provenance\">";

int ac1() {
    const Composition c = song({80, 80, 80, 80});
    const auto m = mark();
    auto with = exporter::toMusicXml(c, &m);
    auto without = exporter::toMusicXml(c);
    check(with.ok() && without.ok(), "scores written");
    if (!with.ok() || !without.ok()) return 1;
    const std::string id = identification(with->xml);
    check(count(with->xml, kField) == 1, "the marked score holds the field once");
    check(id.find(kField + m.text() + "</miscellaneous-field>") != std::string::npos, "the field sits in the identification block with the mark text");
    check(without->xml.find("midigenesis-ai-provenance") == std::string::npos, "an unmarked score holds no mark");
    return 0;
}

int ac2() {
    const mgtest::ScopedTempDir temp("mg2320-ac2-");
    check(temp.ok(), "temp dir");
    exporter::BundleOptions bo;
    bo.renderAudio = false;
    bo.includeVariations = false;
    bo.aiProvenance = mark();
    auto b = exporter::exportBundle(song({80, 80, 80, 80}), nullptr, pathToUtf8(temp.path()), "song", bo);
    check(b.ok(), "bundle exported");
    if (!b.ok()) return 1;
    const std::string xml = readAll(pathFromUtf8(b->directory) / "score.musicxml");
    check(identification(xml).find(kField + mark().text() + "</miscellaneous-field>") != std::string::npos, "score.musicxml carries the mark in its identification block");
    auto back = exporter::readMusicXml(xml);
    check(back.ok(), "score reads back");
    if (back.ok()) {
        const auto it = back->song.metadata.find("ai_provenance");
        check(it != back->song.metadata.end() && it->second == mark().text(), "the read-back song carries the same mark text");
    }
    return 0;
}

int ac3() {
    auto mx = exporter::toMusicXml(song({30, 30, 100}));
    check(mx.ok(), "score written");
    if (!mx.ok()) return 1;
    const std::string& xml = mx->xml;
    check(count(xml, "<dynamics>") == 2, "two dynamics marks (first onset, one change), got " + std::to_string(count(xml, "<dynamics>")));
    const auto pp = xml.find("<dynamics><pp/></dynamics>"), f = xml.find("<dynamics><f/></dynamics>");
    check(pp != std::string::npos && f != std::string::npos && pp < f, "pp then f");
    check(count(xml, "<sound dynamics=\"") == 2, "each mark carries a playback loudness");
    bool changed = false;
    for (const auto& d : mx->drops) {
        if (d.kind == "velocities") changed = d.disposition == "changed";
        check(!(d.kind == "velocities" && d.disposition == "dropped"), "velocities never dropped");
    }
    check(changed, "the velocities item says changed");
    return 0;
}

int ac4() {
    Composition c = song({80, 80, 80, 80, 80, 80, 80, 80, 80, 80, 80, 80, 80, 80, 80, 80});
    const char* symbols[] = {"C", "Am7", "F", "G7"};
    const int roots[] = {0, 9, 5, 7};
    for (int i = 0; i < 4; ++i) {
        ChordEvent ch;
        ch.start = i * 1920;
        ch.duration = 1920;
        ch.symbol = symbols[i];
        ch.root = roots[i];
        c.chords.push_back(ch);
    }
    exporter::ScoreOptions on;
    on.chordSymbols = true;
    auto with = exporter::toMusicXml(c, nullptr, on);
    auto without = exporter::toMusicXml(c);
    check(with.ok() && without.ok(), "scores written");
    if (!with.ok() || !without.ok()) return 1;
    check(count(with->xml, "<harmony") == 4, "four chord symbols written, got " + std::to_string(count(with->xml, "<harmony")));
    check(without->xml.find("<harmony") == std::string::npos, "no chord symbol without the option");
    auto back = exporter::readMusicXml(with->xml);
    check(back.ok(), "score reads back");
    if (!back.ok()) return 1;
    const auto& got = back->song.chords;
    const Tick scale = back->song.timeMap.ppq() / c.timeMap.ppq();
    check(got.size() == 4, "four chords read back, got " + std::to_string(got.size()));
    for (std::size_t i = 0; i < got.size() && i < 4; ++i)
        check(got[i].root == roots[i] && got[i].start == c.chords[i].start * scale, std::string("chord ") + symbols[i] + " read back with its root and place");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg2320_musicxml_part2_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac1") rc = ac1();
    else if (which == "ac2") rc = ac2();
    else if (which == "ac3") rc = ac3();
    else if (which == "ac4") rc = ac4();
    else std::printf("usage: mg2320_musicxml_part2_check ac1|ac2|ac3|ac4\n");
    if (rc == 2) return 2;
    if (rc != 0 || failures) {
        std::printf("mg2320_musicxml_part2_check %s: %d FAIL\n", which.c_str(), failures);
        return 1;
    }
    std::printf("mg2320_musicxml_part2_check %s: OK\n", which.c_str());
    return 0;
}
