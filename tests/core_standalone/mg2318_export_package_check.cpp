// MG-2318 (backlog.r8_045.ac01..ac03, extends MG-101): the export package (1) writes the opt-in AI disclosure sidecar
// ai_disclosure.json, which names every MIDI file with the sha256 of its bytes, so a file taken out on its own can be
// matched to its disclosure; (2) keeps the lead-in before the first tempo event of an undeclared-tempo song in song.mid
// and full_composition.mid (planted contrast: the version 2 writer puts a tempo at tick 0); (3) warns when the tempo map
// outlasts the notes. Planted failures: sidecar off writes none; no warning without the late change. Qt-free (mg_core
// only), offline, no audio. Usage: mg2318_export_package_check ac01|ac02|ac03; prints "mg2318_export_package_check <case>: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/ai_provenance.h"
#include "midigenesis/export/daw_warnings.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
namespace fs = std::filesystem;

namespace {

constexpr Tick B = 1920;

Composition song(int bars) {
    Composition c;
    c.title = "package fixture";
    const char* names[] = {"bass", "keys"};
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = names[t];
        tr.role = t == 0 ? TrackRole::Bass : TrackRole::Lead;
        tr.channel = t;
        for (int bar = 0; bar < bars; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * B;
            n.duration = B;
            n.pitch = 40 + 12 * t;
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    return c;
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

std::vector<Tick> tempoTicks(const std::string& bytes) {
    std::vector<Tick> out;
    auto f = midi::readSmf(std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
    if (!f) return {-1};
    for (const auto& t : f.value().tracks)
        for (const auto& e : t.events)
            if (e.isMeta() && e.metaType == 0x51) out.push_back(e.tick);
    return out;
}

std::vector<Tick> noteOnTicks(const std::string& bytes) {
    std::vector<Tick> out;
    auto f = midi::readSmf(std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
    if (!f) return {-1};
    for (const auto& t : f.value().tracks)
        for (const auto& e : t.events)
            if (!e.isMeta() && !e.isSysEx() && e.kind() == 0x90 && e.data.size() == 2 && e.data[1] > 0) out.push_back(e.tick);
    return out;
}

int ac01() {
    const fs::path w = freshWork("mg2318_ac01");
    exporter::AiProvenanceMark mark;
    mark.models = {"model-a"};
    mark.roles = {"composer"};
    mark.appVersion = "test";
    mark.revisionToken = "r1";
    exporter::BundleOptions o = quiet();
    o.aiProvenance = mark;
    o.disclosureSidecar = true;
    o.format0Midi = true;
    auto r = exporter::exportBundle(song(4), nullptr, w.string(), "marked", o);
    CHECK(r.ok());
    auto j = Json::parse(readText(w / "marked" / "ai_disclosure.json"));
    CHECK(j.ok());
    const Json& d = j.value();
    CHECK(d["schema"].asString() == "midigenesis.ai_disclosure" && d["version"].asInt() == 1);
    CHECK(d["ai_involvement"].asString() == "ai_assisted" && d["mark"].asString() == mark.text());
    CHECK(d["models"].size() == 1 && d["models"].asArray()[0].asString() == "model-a");
    CHECK(d["roles"].asArray()[0].asString() == "composer" && d["app"].asString() == "test" && d["revision"].asString() == "r1");
    CHECK(d["licence"].asString().empty());
    // Every MIDI file of the package is listed with the hash of its bytes (full, format 0, per-track files).
    int mids = 0;
    for (const auto& e : fs::recursive_directory_iterator(w / "marked"))
        if (e.path().extension() == ".mid") ++mids;
    CHECK(mids == 4 && d["files"].size() == 4u);
    for (const auto& f : d["files"].asArray()) {
        const std::string bytes = readText(w / "marked" / pathFromUtf8(f["file"].asString()));
        CHECK(!bytes.empty() && f["sha256"].asString() == sha256Hex(bytes) && f["carries_mark"].asBool());
    }
    CHECK(d["files"].asArray()[0]["file"].asString() == "full_composition.mid");
    // manifest.json lists the sidecar.
    auto m = Json::parse(readText(w / "marked" / "manifest.json"));
    CHECK(m.ok() && m.value()["files"].contains("ai_disclosure.json"));

    // No mark: none_recorded, nothing invented.
    exporter::BundleOptions plain = quiet();
    plain.disclosureSidecar = true;
    CHECK(exporter::exportBundle(song(4), nullptr, w.string(), "plain", plain).ok());
    auto p = Json::parse(readText(w / "plain" / "ai_disclosure.json"));
    CHECK(p.ok() && p.value()["ai_involvement"].asString() == "none_recorded" && p.value()["mark"].isNull());
    CHECK(p.value()["models"].size() == 0u && p.value()["roles"].size() == 0u && p.value()["revision"].isNull());
    for (const auto& f : p.value()["files"].asArray()) CHECK(!f["carries_mark"].asBool());

    // Planted failure (MG-101 behaviour): option off, no sidecar, the manifest does not name one, the MIDI bytes are equal.
    CHECK(exporter::exportBundle(song(4), nullptr, w.string(), "off", quiet()).ok());
    CHECK(!fs::exists(w / "off" / "ai_disclosure.json"));
    CHECK(!Json::parse(readText(w / "off" / "manifest.json")).value()["files"].contains("ai_disclosure.json"));
    CHECK(readText(w / "off" / "full_composition.mid") == readText(w / "plain" / "full_composition.mid"));
    std::error_code ec;
    fs::remove_all(w, ec);
    return 0;
}

midi::RawEvent ev(Tick t, std::uint8_t status, std::vector<std::uint8_t> data, std::uint8_t metaType = 0) {
    midi::RawEvent e;
    e.tick = t;
    e.status = status;
    e.metaType = metaType;
    e.data = std::move(data);
    return e;
}

int ac02() {
    // A planted file: notes at ticks 0 and 480, its first tempo event (100 BPM) at tick 960.
    midi::SmfFile f;
    f.format = 1;
    f.division = 480;
    midi::RawTrack conductor;
    conductor.events = {ev(960, 0xFF, {0x09, 0x27, 0xC0}, 0x51), ev(1920, 0xFF, {}, 0x2F)};
    midi::RawTrack part;
    part.events = {ev(0, 0x90, {60, 100}), ev(240, 0x80, {60, 0}), ev(480, 0x90, {62, 100}), ev(720, 0x80, {62, 0}),
                   ev(1920, 0xFF, {}, 0x2F)};
    f.tracks = {conductor, part};
    midi::ImportReport rep;
    auto c = midi::smfToComposition(f, rep);
    CHECK(c.ok() && !c.value().tempoDeclared);

    const fs::path w = freshWork("mg2318_ac02");
    exporter::ProductionOptions po;
    po.name = "song";
    CHECK(exporter::exportProductionMidi(c.value(), w.string(), po).ok());
    const std::string songMid = readText(w / "song" / "song.mid");
    CHECK(tempoTicks(songMid) == std::vector<Tick>{960});
    CHECK(noteOnTicks(songMid) == (std::vector<Tick>{0, 480}));
    CHECK(exporter::exportBundle(c.value(), nullptr, w.string(), "bundle", quiet()).ok());
    const std::string full = readText(w / "bundle" / "full_composition.mid");
    CHECK(tempoTicks(full) == std::vector<Tick>{960});
    CHECK(noteOnTicks(full) == (std::vector<Tick>{0, 480}));
    {
        auto back = midi::readSmf(std::vector<std::uint8_t>(full.begin(), full.end()));
        CHECK(back.ok());
        for (const auto& e : back.value().tracks[0].events)
            if (e.isMeta() && e.metaType == 0x51) CHECK(e.data == (std::vector<std::uint8_t>{0x09, 0x27, 0xC0}));
    }
    // Planted contrast: the version 2 writer (before chore OPP-14) puts a tempo at tick 0, which this test tells apart.
    const auto v2 = midi::writeSmf(midi::compositionToSmf(c.value(), midi::SmfExportVersion::V2));
    const auto v2Ticks = tempoTicks(std::string(v2.begin(), v2.end()));
    CHECK(!v2Ticks.empty() && v2Ticks.front() == 0);
    std::error_code ec;
    fs::remove_all(w, ec);
    return 0;
}

int ac03() {
    Composition late = song(4);  // the last note ends at tick 7680, in bar 4
    late.timeMap.setTempoMicros(5 * B, 600000);  // a tempo change at bar 6
    const auto warnings = exporter::dawExportWarnings(late);
    CHECK(warnings.size() == 1 && warnings[0].code == "tempo_map_outlasts_notes");
    CHECK(warnings[0].text == "tempo_map_outlasts_notes: the last tempo or meter change is at bar 6 (tick 9600), after the last note "
                              "ends at bar 4 (tick 7680); a DAW may extend the song with silence");
    // Planted failure / contrast: no late change, no warning; a change at the end tick is not after it; no notes, none.
    CHECK(exporter::dawExportWarnings(song(4)).empty());
    Composition atEnd = song(4);
    atEnd.timeMap.setTempoMicros(4 * B, 600000);
    CHECK(exporter::dawExportWarnings(atEnd).empty());
    Composition meterLate = song(4);
    meterLate.timeMap.setMeter(6, 3, 4);  // 0-based bar 6 = bar 7
    CHECK(exporter::dawExportWarnings(meterLate).size() == 1 &&
          exporter::dawExportWarnings(meterLate)[0].text.find("at bar 7 (tick 11520)") != std::string::npos);
    Composition empty;
    empty.timeMap.setTempoMicros(4 * B, 600000);
    CHECK(exporter::dawExportWarnings(empty).empty());
    // Both export results carry it, and the files are those written without the warning.
    const fs::path w = freshWork("mg2318_ac03");
    exporter::ProductionOptions po;
    po.name = "song";
    auto pr = exporter::exportProductionMidi(late, w.string(), po);
    CHECK(pr.ok() && pr.value().dawWarnings == std::vector<std::string>{warnings[0].text});
    auto br = exporter::exportBundle(late, nullptr, w.string(), "bundle", quiet());
    CHECK(br.ok() && br.value().dawWarnings == std::vector<std::string>{warnings[0].text});
    auto calm = exporter::exportBundle(song(4), nullptr, w.string(), "calm", quiet());
    CHECK(calm.ok() && calm.value().dawWarnings.empty());
    std::error_code ec;
    fs::remove_all(w, ec);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2318_export_package_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac01") rc = ac01();
    else if (which == "ac02") rc = ac02();
    else if (which == "ac03") rc = ac03();
    else std::fprintf(stderr, "usage: mg2318_export_package_check ac01|ac02|ac03\n");
    if (rc == 0) std::printf("mg2318_export_package_check %s: OK\n", which.c_str());
    return rc;
}
