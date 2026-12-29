// MG-1529, MG-1532: exports that leave out muted tracks, keep the order of bank selects, ignore solo and stop when the target
// changed. Modes: exclude_muted, bank, solo, target, file_list.
// MG-1517: studio_production SONG PARENT NAME writes the guided export's production items (song file, track files, stem
// metadata) of a project into PARENT/NAME and prints its report lines between REPORT-BEGIN and REPORT-END, for
// tests/cli/export_studio_production.cmake to compare with `midigenesis midi-export`.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/export_assistant.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/smf.h"
#include "mg_temp_dir.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::exporter;
namespace fs = std::filesystem;

// "Sketch" is muted and the only part that plays key 100.
Composition song() {
    Composition c;
    c.title = "Guarded";
    c.timeMap.setTempo(0, 120);
    c.sections = {{"a", "a", 0, 2, 0.5, 0.5, false}};
    const std::vector<std::pair<std::string, TrackRole>> parts = {{"Sketch", TrackRole::Lead}, {"Bass", TrackRole::Bass}, {"Pad", TrackRole::Pad}};
    for (std::size_t i = 0; i < parts.size(); ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = parts[i].first;
        t.role = parts[i].second;
        t.channel = static_cast<int>(i);
        t.muted = i == 0;
        for (int n = 0; n < 4; ++n) t.notes.push_back({c.allocateId(), Tick(n) * 480, 600, i == 0 ? 100 : 40 + 12 * static_cast<int>(i), 90});
        c.tracks.push_back(t);
    }
    return c;
}

std::string text(const fs::path& p) {
    auto r = readText(p.string());
    return r.ok() ? std::move(r).take() : std::string();
}
std::map<std::string, std::string> files(const fs::path& root) {
    std::map<std::string, std::string> out;
    if (!fs::exists(root)) return out;
    for (const auto& e : fs::recursive_directory_iterator(root))
        if (e.is_regular_file()) out[fs::relative(e.path(), root).generic_string()] = text(e.path());
    return out;
}
// How often a MIDI file starts the key; -1 when it cannot be read.
int starts(const std::string& bytes, int key) {
    const auto f = midi::readSmf({bytes.begin(), bytes.end()});
    if (!f.ok()) return -1;
    int n = 0;
    for (const auto& t : f.value().tracks)
        for (const auto& e : t.events) n += !e.isMeta() && !e.isSysEx() && e.kind() == 0x90 && e.data[0] == key && e.data[1] > 0 ? 1 : 0;
    return n;
}

int excludeMuted(const fs::path& dir) {
    const Composition c = song();
    BundleOptions opt;
    opt.renderAudio = false;
    opt.format0Midi = true;
    const auto usual = exportBundle(c, nullptr, dir.string(), "usual", opt);
    CHECK(usual.ok());
    opt.excludeMuted = true;
    const auto heard = exportBundle(c, nullptr, dir.string(), "heard", opt);
    CHECK(heard.ok());
    const auto before = files(dir / "usual"), after = files(dir / "heard");
    CHECK(starts(before.at("full_composition.mid"), 100) == 4);
    int midiFiles = 0;
    for (const auto& [name, bytes] : after) {
        if (name.size() < 4 || name.substr(name.size() - 4) != ".mid") continue;
        CHECK(starts(bytes, 100) == 0);
        ++midiFiles;
    }
    CHECK(midiFiles >= 4 && !after.count("tracks/01_Sketch.mid") && after.count("tracks/02_Bass.mid") && after.at("tracks/02_Bass.mid") == before.at("tracks/02_Bass.mid"));
    CHECK(before.at("score.musicxml").find("Sketch") != std::string::npos && after.at("score.musicxml").find("Sketch") == std::string::npos);
    CHECK(after.at("composition.json") == before.at("composition.json"));  // the whole song is still there
    const auto& items = heard.value().dropReport.items;
    const auto muted = std::find_if(items.begin(), items.end(), [](const ExportDrop& d) { return d.kind == "muted_track"; });
    CHECK(muted != items.end() && muted->track == 0 && muted->trackName == "Sketch");
    for (const auto& d : items)  // the numbers are those of the song
        if (d.track >= 0) CHECK(d.trackName == c.tracks[static_cast<std::size_t>(d.track)].name);
    CHECK(std::any_of(items.begin(), items.end(), [](const ExportDrop& d) { return d.trackName == "Pad"; }));

    Composition silent = c;
    for (auto& t : silent.tracks) t.muted = true;
    const auto refused = exportBundle(silent, nullptr, dir.string(), "silent", opt);
    CHECK(!refused.ok() && refused.error().code == "bundle.all_muted" && !fs::exists(dir / "silent"));
    return 0;
}

// MG-1529 FR-004: a score too long to be read back (more than 100000 quarter notes) says so, instead of listing nothing.
int unreadableScore(const fs::path& dir) {
    Composition c = song();
    c.timeMap.setMeter(0, 64, 1);
    c.sections.clear();
    for (auto& t : c.tracks)
        for (auto& n : t.notes) n.start += c.timeMap.barToTick(390);
    BundleOptions opt;
    opt.renderAudio = false;
    opt.includeVariations = false;
    const auto b = exportBundle(c, nullptr, dir.string(), "long", opt);
    if (!b.ok()) std::fprintf(stderr, "long: %s\n", b.error().message.c_str());
    CHECK(b.ok() && b.value().notation.size() == 1);
    CHECK(b.value().notation[0].text().find("could not be read back") != std::string::npos);
    const auto clean = exportBundle(song(), nullptr, dir.string(), "clean", opt);
    CHECK(clean.ok() && clean.value().notation.empty());
    return 0;
}

// Program change, then bank select, in the stored order of a score.
Composition banked() {
    Composition c = song();
    for (auto& t : c.tracks) {
        t.muted = false;
        t.controls = {{960, ControlType::ControlChange, 0, 3}, {960, ControlType::ControlChange, 32, 4}, {960, ControlType::ControlChange, 7, 90}, {960, ControlType::ProgramChange, 12, 0}};
        t.sortEvents();
    }
    c.tracks[1].notes[2].articulation = Articulation::Staccato;
    return c;
}
int bank() {
    const Composition c = banked();
    for (const char* map : {"keyswitch-basic", "cc-basic"}) {
        ProductionOptions opt;
        opt.articulation = builtinArticulationMap(map, c.timeMap.ppq()).value();
        const auto built = buildProductionSmf(c, opt);
        CHECK(built.ok());
        const auto written = midi::readSmf(midi::writeSmf(built.value().song));
        CHECK(written.ok() && written.value().tracks.size() == 4);
        for (std::size_t i = 1; i < 4; ++i) {
            std::string order;
            for (const auto& e : written.value().tracks[i].events) {
                if (e.tick != 960 || e.isMeta()) continue;
                if (e.kind() == 0xC0) order += "P";
                if (e.kind() == 0xB0 && (e.data[0] == 0 || e.data[0] == 32)) order += "B";
            }
            CHECK(order == "BBP");
        }
    }
    return 0;
}

int solo(const fs::path& dir) {
    const Composition c = song();
    Composition soloed = c;
    soloed.tracks[2].solo = true;
    const std::string kept = toJson(soloed).dump();
    CHECK(midi::writeSmf(midi::compositionToSmf(c)) == midi::writeSmf(midi::compositionToSmf(soloed)));
    CHECK(toMusicXml(c).value().xml == toMusicXml(soloed).value().xml);
    ProductionOptions opt;
    opt.name = "song";
    for (const bool leaveOut : {false, true}) {
        opt.excludeMuted = leaveOut;
        const fs::path a = dir / (leaveOut ? "a1" : "a0"), b = dir / (leaveOut ? "b1" : "b0");
        fs::create_directories(a);
        fs::create_directories(b);
        CHECK(exportProductionMidi(c, a.string(), opt).ok() && exportProductionMidi(soloed, b.string(), opt).ok());
        const auto first = files(a), second = files(b);
        CHECK(first.size() > 3);
        for (const auto& [name, bytes] : first)
            if (name.size() > 4 && name.substr(name.size() - 4) == ".mid") CHECK(second.at(name) == bytes);
    }
    CHECK(toJson(soloed).dump() == kept);
    return 0;
}

int target(const fs::path& dir) {
    const Composition c = song();
    AssistantChoice choice;
    choice.name = "song";
    const std::string parent = dir.string();
    const auto yes = [](const std::vector<std::string>&) { return true; };
    const auto changed = [](const Result<AssistantResult>& r) { return !r.ok() && r.error().code == "export.target_changed"; };
    const auto write = [](const fs::path& p, const std::string& s) {
        fs::create_directories(p.parent_path());
        std::ofstream(p, std::ios::binary) << s;
    };
    // A planned file appeared after the list was shown.
    auto shown = planAssistantExport(c, parent, choice);
    CHECK(shown.ok());
    write(dir / "song" / "song.mid", "mine");
    CHECK(changed(runAssistantExport(c, parent, choice, yes, nullptr, &shown.value())));
    CHECK(files(dir / "song").size() == 1 && text(dir / "song" / "song.mid") == "mine");
    // The new list says so, and the export goes on. A file outside the list does not matter.
    shown = planAssistantExport(c, parent, choice);
    write(dir / "song" / "readme.txt", "mine");
    CHECK(shown.ok() && runAssistantExport(c, parent, choice, yes, nullptr, &shown.value()).ok());
    // A file was written while the question was open.
    shown = planAssistantExport(c, parent, choice);
    CHECK(shown.ok());
    const auto meanwhile = [&](const std::vector<std::string>&) {
        write(dir / "song" / "stems.json", "theirs");
        return true;
    };
    CHECK(changed(runAssistantExport(c, parent, choice, meanwhile, nullptr, &shown.value())));
    CHECK(text(dir / "song" / "stems.json") == "theirs" && starts(text(dir / "song" / "song.mid"), 100) == 4);
    // A file went away.
    shown = planAssistantExport(c, parent, choice);
    fs::remove(dir / "song" / "stems.json");
    CHECK(shown.ok() && changed(runAssistantExport(c, parent, choice, yes, nullptr, &shown.value())));
    CHECK(!fs::exists(dir / "song" / "stems.json"));
    return 0;
}

int fileList(const fs::path& dir) {
    const Composition c = song();
    int number = 0;
    for (const bool leaveOut : {false, true})
        for (const bool sounds : {false, true}) {
            AssistantChoice choice;
            choice.name = "song" + std::to_string(number++);
            choice.excludeMuted = leaveOut;
            choice.programChanges = sounds;
            const auto plan = planAssistantExport(c, dir.string(), choice);
            CHECK(plan.ok());
            const auto run = runAssistantExport(c, dir.string(), choice, nullptr, nullptr, &plan.value());
            CHECK(run.ok());
            std::set<std::string> listed, written;
            for (const auto& f : plan.value().files) listed.insert(f.relative);
            for (const auto& [name, bytes] : files(dir / choice.name)) written.insert(name);
            CHECK(listed == written);
            CHECK(listed.count("stems/01-Sketch.mid") == (leaveOut ? 0u : 1u) && listed.count("stems/02-Bass.mid") == 1);
            CHECK(starts(text(dir / choice.name / (choice.name + ".mid")), 100) == (leaveOut ? 0 : 4));
        }
    return 0;
}
int studioProduction(const std::string& songPath, const std::string& parent, const std::string& name) {
    auto c = loadProject(songPath);
    CHECK(c.ok());
    AssistantChoice choice;  // the dialog's production items; audio previews and clips off (their defaults)
    choice.name = name;
    const auto plan = planAssistantExport(c.value(), parent, choice);
    CHECK(plan.ok());
    const auto run = runAssistantExport(c.value(), parent, choice, nullptr, nullptr, &plan.value());
    CHECK(run.ok() && !run.value().cancelled);
    CHECK(run.value().songFile == name + ".mid");
    std::printf("REPORT-BEGIN\n");
    for (const auto& line : midiExportReportText(run.value().songFile, run.value().midiReport)) std::printf("%s\n", line.c_str());
    std::printf("REPORT-END\n");
    return 0;
}
// MG-1786: window_production SONG PARENT NAME [production-drop-conductor] writes the production MIDI of a project as the
// studio window does (MainWindow::exportProductionMidiTo: the shared default, nothing chosen) into PARENT/NAME. The test-only
// planted fault removes the tempo map track of the song file afterwards, so the comparison with the headless route must fail.
int windowProduction(const std::string& songPath, const std::string& parent, const std::string& name, bool dropConductor) {
    auto c = loadProject(songPath);
    CHECK(c.ok());
    const ProductionOptions opt = defaultProductionOptions(name, c.value().timeMap.ppq());
    const auto r = exportProductionMidi(c.value(), parent, opt);
    CHECK(r.ok());
    if (dropConductor) {
        const std::string song = pathToUtf8(fs::path(pathFromUtf8(parent)) / pathFromUtf8(name) / pathFromUtf8(name + ".mid"));
        auto bytes = midi::readFileBytes(song);
        CHECK(bytes.ok());
        auto smf = midi::readSmf(bytes.value());
        CHECK(smf.ok() && smf.value().tracks.size() > 1);
        smf.value().tracks.erase(smf.value().tracks.begin());
        CHECK(midi::writeFileAtomic(song, midi::writeSmf(smf.value())));
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(export_guard_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "studio_production") {
        if (argc != 5) return 2;
        const int failed = studioProduction(argv[2], argv[3], argv[4]);
        if (failed == 0) std::printf("export_guard_check %s: OK\n", mode.c_str());
        return failed;
    }
    if (mode == "window_production") {
        if (argc != 5 && !(argc == 6 && std::string(argv[5]) == "production-drop-conductor")) return 2;
        const int failed = windowProduction(argv[2], argv[3], argv[4], argc == 6);
        if (failed == 0) std::printf("export_guard_check %s: OK\n", mode.c_str());
        return failed;
    }
    const mgtest::ScopedTempDir temp("mg_export_guard_");
    CHECK(temp.ok());
    const int failed = mode == "exclude_muted" ? (excludeMuted(temp.path()) || unreadableScore(temp.path())) : mode == "bank" ? bank() : mode == "solo" ? solo(temp.path())
                     : mode == "target" ? target(temp.path()) : mode == "file_list" ? fileList(temp.path()) : 2;
    if (failed == 0) std::printf("export_guard_check %s: OK\n", mode.c_str());
    return failed;
}
