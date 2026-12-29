// MG-2991 (CTest backlog.cap_export_roundtrip_report.ac01): the round-trip report of an export. Qt-free, mg_core.
//   ac1  a planted expressive song keeps its intent in the score and the MIDI file and each lists its losses; a score
//        whose performed onsets or dynamics were taken out is rejected by the named check; legato comes back from the
//        score; the bundle writes roundtrip_report.json only when asked.
// Usage: mg_core_tests mg2991_roundtrip_report_check ac1
#include "mg_temp_dir.h"
#include "mg_test_main.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <regex>
#include <set>
#include <string>
#include <utility>

#include "midigenesis/core/fs.h"
#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/roundtrip_report.h"
#include "midigenesis/midi/smf.h"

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

// Off-grid onsets, velocities over four dynamics levels, staccato, accent and two legato runs split by a plain note.
Composition plantedSong() {
    Composition c;
    c.title = "roundtrip";
    c.timeMap.setTempo(0, 100);
    c.key = {0, "major"};
    c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    t.role = TrackRole::Piano;
    struct N { Tick start; int pitch, velocity; Articulation art; };
    const N notes[] = {{0, 60, 40, Articulation::Normal},     {485, 62, 60, Articulation::Staccato}, {960, 64, 90, Articulation::Accent},
                       {1437, 65, 70, Articulation::Legato},  {1920, 67, 50, Articulation::Legato},  {2400, 69, 100, Articulation::Normal},
                       {2885, 71, 30, Articulation::Legato},  {3360, 72, 80, Articulation::Legato},  {3840, 74, 110, Articulation::Tenuto}};
    for (const N& n : notes) {
        Note x;
        x.id = c.allocateId();
        x.start = n.start;
        x.duration = 400;
        x.pitch = n.pitch;
        x.velocity = n.velocity;
        x.articulation = n.art;
        t.notes.push_back(x);
    }
    c.tracks.push_back(t);
    return c;
}

const exporter::RoundTripCheck* findCheck(const exporter::RoundTripFile& f, const std::string& name) {
    for (const auto& c : f.checks)
        if (c.name == name) return &c;
    return nullptr;
}
const exporter::RoundTripFile* findFile(const exporter::RoundTripReport& r, const std::string& target) {
    for (const auto& f : r.files)
        if (f.target == target) return &f;
    return nullptr;
}
std::set<std::pair<int, Tick>> legatoNotes(const Composition& c, Tick scale) {
    std::set<std::pair<int, Tick>> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.articulation == Articulation::Legato) out.insert({n.pitch, n.start / scale});
    return out;
}

int ac1() {
    const Composition song = plantedSong();
    auto score = exporter::toMusicXml(song);
    check(score.ok(), "score written");
    if (!score.ok()) return 1;
    const std::string& xml = score->xml;
    const auto midiBytes = midi::writeSmf(midi::compositionToSmf(song, midi::SmfExportVersion::V3));

    // The planted song keeps its intent in both files, and each file lists what it lost.
    const auto r = exporter::roundTripReport(song, xml, midiBytes);
    const auto* s = findFile(r, "score.musicxml");
    const auto* m = findFile(r, "full_composition.mid");
    check(s && m && r.files.size() == 2, "two files in the report");
    if (!s || !m) return 1;
    for (const auto* f : {s, m}) {
        check(f->readBackOk, f->target + " read back");
        check(f->intentKept(), f->target + " keeps the intent");
        check(f->matched == 9 && f->notes == 9, f->target + " matches all 9 notes, got " + std::to_string(f->matched));
        check(!f->diagnostics.empty(), f->target + " lists its losses");
        for (const auto& c : f->checks)
            if (c.carried && !c.kept) std::printf("  %s %s: %s\n", f->target.c_str(), c.name.c_str(), c.detail.c_str());
    }
    check(findCheck(*m, "articulations") && !findCheck(*m, "articulations")->carried, "a MIDI file does not carry articulations");
    bool midiArticulationLoss = false;
    for (const auto& d : m->diagnostics) midiArticulationLoss |= d.kind == "articulation";
    check(midiArticulationLoss, "the MIDI file lists its articulation loss");
    check(r.intentKept() && r.summary() == "score intent kept, midi intent kept", "summary: " + r.summary());
    const std::string json = r.toJson().dump(1);
    check(json.find("\"schema\": \"midigenesis.roundtrip_report\"") != std::string::npos, "schema named");
    check(exporter::roundTripReport(song, xml, midiBytes).toJson().dump(1) == json, "deterministic");

    // Planted fault 1: the performed onsets (attack offsets) are not written.
    const std::string noAttacks = std::regex_replace(xml, std::regex(" attack=\"-?[0-9]+\""), "");
    check(noAttacks != xml, "the planted score had attack offsets to take out");
    const auto r1 = exporter::roundTripReport(song, noAttacks, midiBytes);
    const auto* s1 = findFile(r1, "score.musicxml");
    check(s1 && !s1->intentKept() && !r1.intentKept(), "a score without performed onsets is rejected");
    if (s1) {
        const auto* on = findCheck(*s1, "onsets");
        check(on && !on->kept && on->differing == 3 && on->part == 1 && on->bar == 1,
              "onsets fails at part 1 bar 1 with 3 moved notes, got " + std::to_string(on ? on->differing : -1));
    }

    // Planted fault 2: the dynamics marks are not written.
    const std::string noDynamics = std::regex_replace(xml, std::regex("<direction placement=\"below\"><direction-type><dynamics>[^\n]*</direction>\n"), "");
    check(noDynamics != xml, "the planted score had dynamics to take out");
    const auto r2 = exporter::roundTripReport(song, noDynamics, midiBytes);
    const auto* s2 = findFile(r2, "score.musicxml");
    check(s2 && !s2->intentKept(), "a score without dynamics is rejected");
    if (s2) {
        const auto* ld = findCheck(*s2, "loudness_order");
        check(ld && !ld->kept && ld->differing > 0, "loudness_order fails");
    }

    // Legato comes back from the score: "legato" ... "ord.".
    check(xml.find("<words>ord.</words>") != std::string::npos, "the score ends a legato run with ord.");
    auto back = exporter::readMusicXml(xml);
    check(back.ok(), "score reads back");
    if (back.ok()) {
        const Tick scale = back->song.timeMap.ppq() / song.timeMap.ppq();
        std::set<std::pair<int, Tick>> want;
        for (const auto& n : song.tracks[0].notes)
            if (n.articulation == Articulation::Legato) want.insert({n.pitch, n.start});
        check(legatoNotes(back->song, scale) == want, "the read-back legato notes are the song's");
    }

    // The bundle writes the report only when asked.
    const mgtest::ScopedTempDir temp("mg2991-");
    check(temp.ok(), "temp dir");
    exporter::BundleOptions bo;
    bo.renderAudio = false;
    bo.includeVariations = false;
    auto plain = exporter::exportBundle(song, nullptr, pathToUtf8(temp.path()), "plain", bo);
    bo.roundTripReport = true;
    auto with = exporter::exportBundle(song, nullptr, pathToUtf8(temp.path()), "with", bo);
    check(plain.ok() && with.ok(), "bundles exported");
    if (plain.ok() && with.ok()) {
        check(!fs::exists(pathFromUtf8(plain->directory) / "roundtrip_report.json") && plain->roundTrip.empty(), "no report without the option");
        const fs::path rp = pathFromUtf8(with->directory) / "roundtrip_report.json";
        check(fs::exists(rp), "roundtrip_report.json written with the option");
        check(with->roundTrip == "score intent kept, midi intent kept", "bundle summary: " + with->roundTrip);
        // FR-006: every other file has the same bytes; the manifest differs in its one line for the report only.
        const fs::path pd = pathFromUtf8(plain->directory), wd = pathFromUtf8(with->directory);
        const auto bytesOf = [](const fs::path& p) {
            std::ifstream in(p, std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(in), {});
        };
        const auto filesOf = [](const fs::path& root) {
            std::set<std::string> names;
            for (const auto& e : fs::recursive_directory_iterator(root))
                if (e.is_regular_file()) names.insert(pathToUtf8(e.path().lexically_relative(root)));
            return names;
        };
        auto names = filesOf(pd);
        for (const char* f : {"full_composition.mid", "score.musicxml", "export_report.json", "manifest.json"}) check(names.count(f) == 1, std::string(f) + " is in the bundle");
        for (const auto& f : names)
            if (f != "manifest.json") check(bytesOf(pd / pathFromUtf8(f)) == bytesOf(wd / pathFromUtf8(f)), f + " is the same with and without the report");
        names.insert("roundtrip_report.json");
        check(filesOf(wd) == names, "the report is the only added file");
        const auto pm = Json::parse(bytesOf(pd / "manifest.json")), wm = Json::parse(bytesOf(wd / "manifest.json"));
        check(pm.ok() && wm.ok(), "both manifests read");
        if (pm.ok() && wm.ok()) {
            Json listed = Json::object(), all = Json::object();
            for (const auto& [name, entry] : wm.value()["files"].asObject())
                if (name != "roundtrip_report.json") listed[name] = entry;
            for (const auto& [key, value] : wm.value().asObject()) all[key] = key == "files" ? listed : value;
            check(wm.value()["files"].contains("roundtrip_report.json"), "the manifest lists the report");
            check(all.dump() == pm.value().dump(), "the manifest is the same but for the report's entry");
        }
    }
    return 0;
}
}  // namespace

// FR-008: `midigenesis export SONG --dir D --name N --no-audio --roundtrip-report` writes the report and prints its
// summary; without the option neither the file nor the line appears.
int cli(const std::string& exe, const std::string& song, const std::filesystem::path& work) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    auto runExport = [&](const std::string& name, bool option) {
        const fs::path log = work / (name + ".log");
        std::string cmd = "\"" + exe + "\" export \"" + song + "\" --dir \"" + work.string() + "\" --name " + name + " --no-audio" +
                          (option ? " --roundtrip-report" : "") + " > \"" + log.string() + "\" 2>&1";
#ifdef _WIN32
        cmd = "\"" + cmd + "\"";
#endif
        const int rc = std::system(cmd.c_str());
        std::ifstream in(log, std::ios::binary);
        return std::make_pair(rc, std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()));
    };
    const auto with = runExport("with", true);
    check(with.first == 0, "export with --roundtrip-report exits 0");
    check(with.second.find("round-trip: score intent ") != std::string::npos, "the round-trip summary is printed");
    check(fs::exists(work / "with" / "roundtrip_report.json"), "roundtrip_report.json is written");
    const auto without = runExport("without", false);
    check(without.first == 0, "export without the option exits 0");
    check(without.second.find("round-trip:") == std::string::npos && !fs::exists(work / "without" / "roundtrip_report.json"),
          "without the option no report and no summary");
    return 0;
}

MG_TEST_MAIN_ARGS(mg2991_roundtrip_report_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 0;
    if (which == "ac1") {
        rc = ac1();
    } else if (which == "cli" && argc > 4) {
        rc = cli(argv[2], argv[3], argv[4]);
    } else {
        std::printf("usage: mg2991_roundtrip_report_check ac1 | cli <midigenesis> <song.mgproj> <work dir>\n");
        return 2;
    }
    if (rc != 0 || failures) {
        std::printf("mg2991_roundtrip_report_check %s: %d FAIL\n", which.c_str(), failures);
        return 1;
    }
    std::printf("mg2991_roundtrip_report_check %s: OK\n", which.c_str());
    return 0;
}
