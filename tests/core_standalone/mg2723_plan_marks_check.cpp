// MG-2723 (backlog.r8_450.ac01..ac05, extends MG-830): (1) plan marks carry the plan fields a MIDI file cannot hold
// (section type, energy, tension; motifs; the notes made from a motif) and an import gets them back with the chords and
// roles of the song marks; planted contrast: without plan marks energy and tension fall back to 0.5 and no motif is known.
// (2) The AI provenance mark (MG-1225) and licence (MG-2120) of exported MIDI and MusicXML read back into fields; planted
// failure: an unmarked export reads as unmarked, never invented. Qt-free (mg_core only), offline, synthetic fixtures.
// Usage: mg2723_plan_marks_check ac01..ac05; prints "mg2723_plan_marks_check <case>: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/export/ai_provenance.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/plan_marks.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_marks.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
namespace fs = std::filesystem;

namespace {

constexpr Tick B = 1920;

Composition planned() {
    Composition c;
    c.title = "plan fixture";
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "bass" : "keys";
        tr.role = t == 0 ? TrackRole::Bass : TrackRole::Lead;
        tr.channel = t;
        for (int bar = 0; bar < 4; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * B;
            n.duration = B / 2;
            n.pitch = 40 + 24 * t + bar;
            if (t == 1) n.motifId = "m1";  // four motif notes on the keys part
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    Section verse;
    verse.label = "verse";
    verse.type = "verse";
    verse.startBar = 0;
    verse.bars = 2;
    verse.energy = 0.2;
    verse.tension = 0.3;
    Section chorus = verse;
    chorus.label = "chorus";
    chorus.type = "chorus";
    chorus.startBar = 2;
    chorus.energy = 0.9;
    chorus.tension = 0.8;
    c.sections = {verse, chorus};
    MotifDef m;
    m.id = "m1";
    m.degrees = {0, 2, 4};
    m.durations = {480, 480, 960};
    m.provenance = "melody seed 7";
    c.motifs = {m};
    ChordEvent c1;
    c1.start = 0;
    c1.duration = 2 * B;
    c1.symbol = "C";
    c1.roman = "I";
    c1.root = 0;
    c1.pitchClasses = {0, 4, 7};
    ChordEvent c2 = c1;
    c2.start = 2 * B;
    c2.symbol = "G";
    c2.roman = "V";
    c2.root = 7;
    c2.pitchClasses = {7, 11, 2};
    c.chords = {c1, c2};
    return c;
}

std::vector<std::uint8_t> readBytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}

fs::path freshWork(const char* name) {
    const fs::path w = fs::temp_directory_path() / name;
    std::error_code ec;
    fs::remove_all(w, ec);
    fs::create_directories(w);
    return w;
}

exporter::BundleOptions quiet() {
    exporter::BundleOptions o;
    o.renderAudio = false;
    o.includeVariations = false;
    return o;
}

struct Imported {
    Composition c;
    midi::ImportReport rep;
    bool ok = false;
};
Imported importBytes(const std::vector<std::uint8_t>& bytes) {
    Imported out;
    auto f = midi::readSmf(bytes);
    if (!f) return out;
    auto c = midi::smfToComposition(f.value(), out.rep);
    if (!c) return out;
    out.c = c.value();
    out.ok = true;
    return out;
}

int countWarnings(const midi::ImportReport& r, const std::string& code) {
    int n = 0;
    for (const auto& w : r.warnings) n += w.code == code ? 1 : 0;
    return n;
}

// The plan fields of `got` are those of the planted song.
bool planComesBack(const Composition& want, const Composition& got) {
    if (got.sections.size() != want.sections.size() || got.motifs != want.motifs || got.chords.size() != want.chords.size()) return false;
    for (std::size_t i = 0; i < want.sections.size(); ++i) {
        const auto &a = want.sections[i], &b = got.sections[i];
        if (a.type != b.type || a.label != b.label || a.startBar != b.startBar || a.bars != b.bars || a.energy != b.energy || a.tension != b.tension)
            return false;
    }
    for (std::size_t i = 0; i < want.chords.size(); ++i)
        if (got.chords[i].symbol != want.chords[i].symbol || got.chords[i].start != want.chords[i].start) return false;
    if (got.tracks.size() != 2 || got.tracks[0].role != TrackRole::Bass || got.tracks[1].role != TrackRole::Lead) return false;
    int motifNotes = 0;
    for (const auto& t : got.tracks)
        for (const auto& n : t.notes) motifNotes += n.motifId == "m1" ? 1 : 0;
    for (const auto& n : got.tracks[1].notes)
        if (n.motifId != "m1") return false;
    return motifNotes == 4;
}

int ac01() {
    const Composition c = planned();
    const fs::path w = freshWork("mg2723_ac01");
    // Bundle route: full_composition.mid with song marks and plan marks.
    exporter::BundleOptions o = quiet();
    o.songMarks = true;
    o.planMarks = true;
    o.format0Midi = true;
    CHECK(exporter::exportBundle(c, nullptr, w.string(), "with", o).ok());
    auto with = importBytes(readBytes(w / "with" / "full_composition.mid"));
    CHECK(with.ok && planComesBack(c, with.c));
    CHECK(countWarnings(with.rep, "import.plan_mark_ignored") == 0 && countWarnings(with.rep, "import.meta_unsupported") == 0);
    // Only the song file carries them: the format 0 copy and the per-track files do not.
    for (const auto& e : fs::recursive_directory_iterator(w / "with"))
        if (e.path().extension() == ".mid" && e.path().filename() != "full_composition.mid") {
            auto f = midi::readSmf(readBytes(e.path()));
            CHECK(f.ok());
            for (const auto& t : f.value().tracks)
                for (const auto& ev : t.events) CHECK(!midi::isPlanMark(ev));
        }
    // Production route: song.mid.
    exporter::ProductionOptions p;
    p.name = "prod";
    p.songMarks = true;
    p.planMarks = true;
    CHECK(exporter::exportProductionMidi(c, w.string(), p).ok());
    auto prod = importBytes(readBytes(w / "prod" / "prod.mid"));
    CHECK(prod.ok && planComesBack(c, prod.c));

    // Planted contrast (MG-830 behaviour): song marks only, so the plan defaults.
    exporter::BundleOptions s = quiet();
    s.songMarks = true;
    CHECK(exporter::exportBundle(c, nullptr, w.string(), "without", s).ok());
    auto without = importBytes(readBytes(w / "without" / "full_composition.mid"));
    CHECK(without.ok && !planComesBack(c, without.c));
    CHECK(without.c.sections.size() == 2 && without.c.sections[0].energy == 0.5 && without.c.sections[1].tension == 0.5);
    CHECK(without.c.motifs.empty());
    // Off keeps the bytes: the bundle without plan marks equals the song-marked writer's own bytes.
    midi::SmfFile direct = midi::compositionToSmf(c);
    midi::addSongMarks(c, direct);
    CHECK(readBytes(w / "without" / "full_composition.mid") == midi::writeSmf(direct));
    return 0;
}

exporter::AiProvenanceMark mark() {
    exporter::AiProvenanceMark m;
    m.models = {"model-b", "model-a"};
    m.roles = {"composer"};
    m.appVersion = "test";
    m.revisionToken = "r7";
    return m;
}

bool fullyRead(const exporter::ReadProvenance& r, const std::string& licence) {
    return r.marked && r.involvement == "AI-assisted" && r.models == std::vector<std::string>{"model-a", "model-b"} &&
           r.roles == std::vector<std::string>{"composer"} && r.app == "MidiGenesis test" && r.revision == "r7" && r.licence == licence;
}

int ac02() {
    const Composition c = planned();
    const auto m = mark();
    // MIDI.
    midi::SmfFile f = midi::compositionToSmf(c);
    exporter::addToSmf(m, f);
    exporter::addLicenceToSmf("CC BY 4.0", f);
    auto back = midi::readSmf(midi::writeSmf(f));
    CHECK(back.ok() && fullyRead(exporter::readAiProvenance(back.value()), "CC BY 4.0"));
    // MusicXML.
    exporter::ScoreOptions so;
    so.licence = "CC BY 4.0";
    auto x = exporter::toMusicXml(c, &m, so);
    CHECK(x.ok() && fullyRead(exporter::readAiProvenanceXml(x.value().xml), "CC BY 4.0"));
    // Planted failure: unmarked MIDI and score read as unmarked, nothing invented.
    auto plainMidi = exporter::readAiProvenance(midi::compositionToSmf(c));
    CHECK(!plainMidi.marked && plainMidi.involvement.empty() && plainMidi.models.empty() && plainMidi.licence.empty());
    auto plainXml = exporter::toMusicXml(c);
    CHECK(plainXml.ok() && !exporter::readAiProvenanceXml(plainXml.value().xml).marked);
    // A licence without a mark is still given; a text that merely starts like the app name is no mark.
    midi::SmfFile lic = midi::compositionToSmf(c);
    exporter::addLicenceToSmf("All rights reserved", lic);
    midi::RawEvent t;
    t.status = 0xFF;
    t.metaType = 0x01;
    const std::string other = "MidiGenesis made this";
    t.data.assign(other.begin(), other.end());
    lic.tracks.front().events.insert(lic.tracks.front().events.begin(), t);
    const auto onlyLicence = exporter::readAiProvenance(lic);
    CHECK(!onlyLicence.marked && onlyLicence.involvement.empty() && onlyLicence.licence == "All rights reserved");
    return 0;
}

int ac03() {
    const Composition c = planned();
    const fs::path w = freshWork("mg2723_ac03");
    exporter::BundleOptions o = quiet();
    o.aiProvenance = mark();
    o.licence = "CC BY 4.0";
    CHECK(exporter::exportBundle(c, nullptr, w.string(), "marked", o).ok());
    exporter::BundleOptions plain = quiet();
    CHECK(exporter::exportBundle(c, nullptr, w.string(), "plain", plain).ok());
    int markedFiles = 0;
    for (const auto& e : fs::recursive_directory_iterator(w / "marked"))
        if (e.path().extension() == ".mid") {
            auto f = midi::readSmf(readBytes(e.path()));
            CHECK(f.ok() && fullyRead(exporter::readAiProvenance(f.value()), "CC BY 4.0"));
            ++markedFiles;
        }
    CHECK(markedFiles == 3);  // full_composition.mid and the two per-track files
    CHECK(fullyRead(exporter::readAiProvenanceXml(readText(w / "marked" / "score.musicxml")), "CC BY 4.0"));
    // Planted failure: the bundle without the mark carries none.
    int plainFiles = 0;
    for (const auto& e : fs::recursive_directory_iterator(w / "plain"))
        if (e.path().extension() == ".mid") {
            auto f = midi::readSmf(readBytes(e.path()));
            CHECK(f.ok() && !exporter::readAiProvenance(f.value()).marked);
            ++plainFiles;
        }
    CHECK(plainFiles == 3);
    return 0;
}

int ac04() {
    const Composition c = planned();
    const fs::path w = freshWork("mg2723_ac04");
    exporter::BundleOptions o = quiet();
    o.aiProvenance = mark();
    o.licence = "CC BY 4.0";
    CHECK(exporter::exportBundle(c, nullptr, w.string(), "marked", o).ok());
    auto f = midi::readSmf(readBytes(w / "marked" / "full_composition.mid"));
    CHECK(f.ok() && !f.value().tracks.empty());
    const auto& ev = f.value().tracks.front().events;
    CHECK(ev.size() >= 2);
    // The licence is the copyright event (0x02) and the mark a text event (0x01) right after it, both at tick 0 of the first
    // track (after the sequence name the writer puts first).
    std::size_t at = 0;
    while (at < ev.size() && !(ev[at].isMeta() && ev[at].metaType == 0x02)) ++at;
    CHECK(at + 1 < ev.size() && ev[at].tick == 0 && std::string(ev[at].data.begin(), ev[at].data.end()) == "CC BY 4.0");
    CHECK(ev[at + 1].isMeta() && ev[at + 1].metaType == 0x01 && ev[at + 1].tick == 0 &&
          std::string(ev[at + 1].data.begin(), ev[at + 1].data.end()) == mark().text());
    for (std::size_t i = 0; i < at; ++i) CHECK(ev[i].tick == 0 && ev[i].isMeta() && ev[i].metaType == 0x03);
    // Planted failure: without the mark the first track holds no copyright or mark text at all.
    CHECK(exporter::exportBundle(c, nullptr, w.string(), "plain", quiet()).ok());
    auto p = midi::readSmf(readBytes(w / "plain" / "full_composition.mid"));
    CHECK(p.ok());
    for (const auto& e : p.value().tracks.front().events) {
        CHECK(!(e.isMeta() && e.metaType == 0x02));
        CHECK(!(e.isMeta() && e.metaType == 0x01 && std::string(e.data.begin(), e.data.end()).rfind("MidiGenesis AI provenance:", 0) == 0));
    }
    return 0;
}

midi::RawEvent text(Tick tick, const std::string& s) {
    midi::RawEvent e;
    e.tick = tick;
    e.status = 0xFF;
    e.metaType = 0x01;
    e.data.assign(s.begin(), s.end());
    return e;
}

int ac05() {
    // Machine-readable: the reader's JSON names every field.
    const Composition c = planned();
    midi::SmfFile f = midi::compositionToSmf(c);
    exporter::addToSmf(mark(), f);
    exporter::addLicenceToSmf("CC BY 4.0", f);
    CHECK(exporter::readAiProvenance(f).toJson().dump() ==
          "{\"app\":\"MidiGenesis test\",\"involvement\":\"AI-assisted\",\"licence\":\"CC BY 4.0\",\"marked\":true,"
          "\"models\":[\"model-a\",\"model-b\"],\"revision\":\"r7\",\"roles\":[\"composer\"]}");
    CHECK(exporter::readAiProvenance(midi::compositionToSmf(c)).toJson().dump() ==
          "{\"app\":\"\",\"involvement\":\"\",\"licence\":\"\",\"marked\":false,\"models\":[],\"revision\":\"\",\"roles\":[]}");

    // Damaged plan marks are left out, one warning each; the good ones still come back.
    midi::SmfFile d = midi::compositionToSmf(c);
    midi::addSongMarks(c, d);
    midi::addPlanMarks(c, d);
    auto& conductor = d.tracks.front().events;
    auto& keys = d.tracks[2].events;
    conductor.insert(conductor.end() - 1, text(0, "mg:section {not json"));
    conductor.insert(conductor.end() - 1, text(B, R"(mg:section {"bars":1,"energy":1.5,"label":"x","tension":0.1,"type":"x"})"));
    conductor.insert(conductor.end() - 1, text(B + 7, R"(mg:section {"bars":1,"energy":0.1,"label":"x","tension":0.1,"type":"x"})"));
    keys.insert(keys.end() - 1, text(3 * B, R"(mg:motif_note {"motif":"nope","pitch":67})"));
    keys.insert(keys.end() - 1, text(3 * B, R"(mg:motif_note {"motif":"m1","pitch":99})"));
    conductor.insert(conductor.end() - 1, text(0, R"(mg:motif {"degrees":[0],"durations":[480],"id":"m1","provenance":""})"));
    // The writer keeps events in tick order; a planted file need not be, so sort each track before writing.
    for (auto& t : d.tracks)
        std::stable_sort(t.events.begin(), t.events.end() - 1, [](const midi::RawEvent& a, const midi::RawEvent& b) { return a.tick < b.tick; });
    auto damaged = importBytes(midi::writeSmf(d));
    CHECK(damaged.ok);
    CHECK(countWarnings(damaged.rep, "import.plan_mark_ignored") == 6);
    CHECK(countWarnings(damaged.rep, "import.meta_unsupported") == 0);
    CHECK(planComesBack(c, damaged.c));

    // A file without plan marks imports as before: no plan warning, default energy, no motif.
    auto plain = importBytes(midi::writeSmf(midi::compositionToSmf(c)));
    CHECK(plain.ok && countWarnings(plain.rep, "import.plan_mark_ignored") == 0 && plain.c.motifs.empty());
    CHECK(plain.c.sections.size() == 2 && plain.c.sections[0].energy == 0.5);
    for (const auto& t : plain.c.tracks)
        for (const auto& n : t.notes) CHECK(n.motifId.empty());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2723_plan_marks_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac01") rc = ac01();
    else if (which == "ac02") rc = ac02();
    else if (which == "ac03") rc = ac03();
    else if (which == "ac04") rc = ac04();
    else if (which == "ac05") rc = ac05();
    else std::fprintf(stderr, "usage: mg2723_plan_marks_check ac01..ac05\n");
    if (rc == 0) std::printf("mg2723_plan_marks_check %s: OK\n", which.c_str());
    return rc;
}
