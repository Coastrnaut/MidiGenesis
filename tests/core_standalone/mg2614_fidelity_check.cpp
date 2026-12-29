// MG-2614 (extends MG-648, CTest backlog.r8_341.ac01..ac05): the export fidelity report, part 2 of 2. Qt-free, mg_core.
// One planted song is exported once; each test checks export_report.json and then the same check on a planted copy of the
// report (one thing taken away or changed), which must fail.
//   ac1  all three formats (full MIDI, per-track MIDI, score) are read back and counted
//   ac2  velocities become dynamics marks in the score, reported "changed", never "dropped" (the passed MG-648 state)
//   ac3  the drop report is complete (a format with note losses has items) and note intervals match
//   ac4  the bundle holds the per-format counts, the score structure check and the read-back diagnosis
//   ac5  emitted overlaps and integer loss counts per category, in the MIDI and the score paths
// Usage: mg_core_tests mg2614_fidelity_check ac1..ac5
#include "mg_temp_dir.h"
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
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
std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

const char* kFormats[] = {"full_composition.mid", "tracks", "score.musicxml"};
const char* kCategories[] = {"note_missing", "note_added", "note_start", "note_length", "velocity", "articulation"};

// Off-grid onset, a same-pitch overlap, velocities over three dynamics levels, staccato; a second track for the tracks.
Composition plantedSong() {
    Composition c;
    c.title = "fidelity";
    c.timeMap.setTempo(0, 100);
    c.key = {0, "major"};
    c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}};
    Track keys;
    keys.id = c.allocateId();
    keys.name = "Keys";
    keys.role = TrackRole::Piano;
    struct N { Tick start, dur; int pitch, velocity; Articulation art; };
    const N notes[] = {{0, 720, 60, 40, Articulation::Normal}, {480, 420, 60, 60, Articulation::Normal}, {965, 420, 64, 90, Articulation::Staccato},
                       {1440, 420, 67, 100, Articulation::Normal}, {1920, 900, 72, 50, Articulation::Normal}};
    for (const N& n : notes) {
        Note x;
        x.id = c.allocateId();
        x.start = n.start;
        x.duration = n.dur;
        x.pitch = n.pitch;
        x.velocity = n.velocity;
        x.articulation = n.art;
        keys.notes.push_back(x);
    }
    c.tracks.push_back(keys);
    Track bass = keys;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.role = TrackRole::Bass;
    bass.channel = 1;
    bass.notes.clear();
    for (int i = 0; i < 4; ++i) {
        Note x;
        x.id = c.allocateId();
        x.start = i * 480;
        x.duration = 420;
        x.pitch = 36;
        x.velocity = 80;
        bass.notes.push_back(x);
    }
    c.tracks.push_back(bass);
    return c;
}

struct Export {
    Json report;
    std::string score;
    bool ok = false;
};
Export exportOnce() {
    static Export e = [] {
        Export x;
        const mgtest::ScopedTempDir temp("mg2614-");
        exporter::BundleOptions bo;
        bo.renderAudio = false;
        bo.includeVariations = false;
        auto b = exporter::exportBundle(plantedSong(), nullptr, pathToUtf8(temp.path()), "song", bo);
        if (!b.ok()) return x;
        const fs::path dir = pathFromUtf8(b->directory);
        auto j = Json::parse(readAll(dir / "export_report.json"));
        if (!j.ok()) return x;
        x.report = j.value();
        x.score = readAll(dir / "score.musicxml");
        x.ok = true;
        return x;
    }();
    return e;
}

const Json* format(const Json& report, const std::string& target) {
    const Json& list = report["fidelity"]["formats"];
    if (!list.isArray()) return nullptr;
    for (const Json& f : list.asArray())
        if (f["target"].isString() && f["target"].asString() == target) return &f;
    return nullptr;
}
Json deepCopy(const Json& j) { return Json::parse(j.dump()).value(); }
bool isCount(const Json& v) { return v.isInt() && v.asInt() >= 0; }
long long count(const Json& v) { return isCount(v) ? static_cast<long long>(v.asInt()) : -1; }

// The checks of each test, as a list of problems (empty: the report passes).
std::vector<std::string> ac1Problems(const Json& r) {
    std::vector<std::string> p;
    const Json& list = r["fidelity"]["formats"];
    if (!list.isArray() || list.size() != 3) p.push_back("fidelity.formats does not hold three formats");
    for (std::size_t i = 0; i < 3 && list.isArray() && i < list.size(); ++i)
        if (list.asArray()[i]["target"].asString() != kFormats[i]) p.push_back(std::string("format ") + std::to_string(i) + " is not " + kFormats[i]);
    for (const char* t : kFormats) {
        const Json* f = format(r, t);
        if (!f) { p.push_back(std::string(t) + " missing"); continue; }
        if (!(*f)["read_back"]["ok"].isBool() || !(*f)["read_back"]["ok"].asBool()) p.push_back(std::string(t) + " not read back");
        if (count((*f)["notes"]) <= 0 || count((*f)["read"]) <= 0) p.push_back(std::string(t) + " counted no notes");
    }
    return p;
}
std::vector<std::string> ac2Problems(const Json& r, const std::string& score) {
    std::vector<std::string> p;
    if (score.find("<dynamics>") == std::string::npos) p.push_back("no dynamics marks in the score");
    bool changed = false;
    const Json& items = r["items"];
    for (const Json& item : items.isArray() ? items.asArray() : JsonArray{}) {
        if (item["kind"].asString() != "velocities") continue;
        const std::string d = item["disposition"].asString();
        if (d == "dropped") p.push_back("velocities dropped");
        changed |= d == "changed";
    }
    if (!changed) p.push_back("no velocities item says changed");
    return p;
}
std::vector<std::string> ac3Problems(const Json& r) {
    std::vector<std::string> p;
    for (const char* t : kFormats) {
        const Json* f = format(r, t);
        if (!f) { p.push_back(std::string(t) + " missing"); continue; }
        const Json& l = (*f)["losses"];
        const long long noteLosses = count(l["note_missing"]) + count(l["note_added"]) + count(l["note_start"]) + count(l["note_length"]);
        if (noteLosses > 0 && count((*f)["drop_items"]) <= 0) p.push_back(std::string(t) + " has note losses but no drop item");
        if (count((*f)["matched_intervals"]) + count(l["note_start"]) + count(l["note_length"]) < count((*f)["notes"]) - count(l["note_missing"]))
            p.push_back(std::string(t) + " matched intervals do not add up");
    }
    const Json* full = format(r, "full_composition.mid");
    if (full && count((*full)["matched_intervals"]) < count((*full)["notes"]) - 1) p.push_back("the full MIDI file matches fewer notes than it did not rewrite");
    return p;
}
std::vector<std::string> ac4Problems(const Json& r) {
    std::vector<std::string> p;
    if (!r["fidelity"].isObject()) p.push_back("no fidelity block");
    for (const char* t : kFormats)
        if (const Json* f = format(r, t); !f || !isCount((*f)["drop_items"])) p.push_back(std::string(t) + " has no drop count");
    if (!r["musicxmlStructure"].isObject()) p.push_back("no structure check");
    if (!r["interchange"]["read_back"].isObject()) p.push_back("no read-back diagnosis");
    return p;
}
std::vector<std::string> ac5Problems(const Json& r) {
    std::vector<std::string> p;
    for (const char* t : kFormats) {
        const Json* f = format(r, t);
        if (!f) { p.push_back(std::string(t) + " missing"); continue; }
        if (!isCount((*f)["overlaps"])) p.push_back(std::string(t) + " overlaps is not a count");
        for (const char* k : kCategories)
            if (!isCount((*f)["losses"][k])) p.push_back(std::string(t) + " loss " + k + " is not a count");
    }
    return p;
}

// Runs `problems` on the real report (must be empty) and on a planted copy (must not be).
// FR-004: the writer shortens overlaps itself, so a file that holds them is made here: the second, fourth and fifth note
// of a clean file are given the key of the note that still sounds. 0-480 with 240-720 is one pair; 960-1440, 1200-1680 and
// 1560-2040 are two more, each note against the one before it.
void overlapsAreCounted() {
    Composition song;
    Track t;
    t.id = song.allocateId();
    t.name = "Keys";
    t.role = TrackRole::Piano;
    const std::pair<Tick, int> notes[] = {{0, 60}, {240, 72}, {960, 60}, {1200, 72}, {1560, 74}};
    for (const auto& [start, pitch] : notes) t.notes.push_back({song.allocateId(), start, 480, pitch, 90});
    song.tracks.push_back(t);
    const auto counted = [&](bool overlapping) {
        midi::SmfFile f = midi::compositionToSmf(song);
        for (auto& track : f.tracks)
            for (auto& e : track.events)
                if (overlapping && !e.isMeta() && !e.isSysEx() && !e.data.empty() && (e.kind() == 0x90 || e.kind() == 0x80) && (e.data[0] == 72 || e.data[0] == 74)) e.data[0] = 60;
        const auto formats = exporter::exportFidelity(song, midi::writeSmf(f), {}, nullptr, {});
        for (const auto& one : formats)
            if (one.target == "full_composition.mid") return one.overlaps;
        return -1;
    };
    check(counted(false) == 0, "no overlap in the file as it is written");
    check(counted(true) == 3, "three overlapping pairs of one key are counted, got " + std::to_string(counted(true)));
}

int run(const char* name, const std::function<std::vector<std::string>(const Json&)>& problems, const std::function<void(Json&)>& plant) {
    const Export e = exportOnce();
    check(e.ok, "bundle exported");
    if (!e.ok) return 1;
    for (const auto& p : problems(e.report)) check(false, std::string(name) + ": " + p);
    Json planted = deepCopy(e.report);
    plant(planted);
    check(!problems(planted).empty(), std::string(name) + ": the planted report is not rejected");
    return 0;
}

// Rebuilds the formats of `r` with `edit` applied to the one named `target`.
void editFormat(Json& r, const std::string& target, const std::function<void(Json&)>& edit) {
    Json rebuilt = Json::array();
    for (Json f : r["fidelity"]["formats"].asArray()) {
        f = deepCopy(f);
        if (f["target"].asString() == target) edit(f);
        rebuilt.push(f);
    }
    r["fidelity"]["formats"] = rebuilt;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg2614_fidelity_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac1") {
        rc = run("ac1", ac1Problems, [](Json& r) {
            Json kept = Json::array();
            for (const Json& f : r["fidelity"]["formats"].asArray())
                if (f["target"].asString() != "tracks") kept.push(deepCopy(f));
            r["fidelity"]["formats"] = kept;  // planted: one format left out
        });
    } else if (which == "ac2") {
        const Export e = exportOnce();
        rc = run("ac2", [&](const Json& r) { return ac2Problems(r, e.score); }, [](Json& r) {
            Json rebuilt = Json::array();
            for (const Json& item : r["items"].asArray()) {
                Json x = deepCopy(item);
                if (x["kind"].asString() == "velocities") x["disposition"] = "dropped";  // planted: MG-648 as passed
                rebuilt.push(x);
            }
            r["items"] = rebuilt;
        });
    } else if (which == "ac3") {
        const Export e = exportOnce();
        if (e.ok) {
            const Json* full = format(e.report, "full_composition.mid");
            check(full && count((*full)["losses"]["note_length"]) > 0, "the planted overlap shows as a note length loss of the full MIDI file");
        }
        rc = run("ac3", ac3Problems, [](Json& r) {
            editFormat(r, "full_composition.mid", [](Json& f) { f["drop_items"] = 0; });  // planted: the rewrite item gone
        });
    } else if (which == "ac4") {
        rc = run("ac4", ac4Problems, [](Json& r) {
            Json copy = Json::object();
            for (const char* k : {"items", "fidelity", "interchange"}) copy[k] = r[k];
            r = copy;  // planted: the structure check left out
        });
    } else if (which == "ac5") {
        const Export e = exportOnce();
        if (e.ok) {
            const Json* score = format(e.report, "score.musicxml");
            check(score && count((*score)["losses"]["velocity"]) > 0, "the score path counts its velocity losses");
            const Json* full = format(e.report, "full_composition.mid");
            check(full && count((*full)["losses"]["articulation"]) == 1, "the MIDI path counts the staccato it cannot carry");
        }
        overlapsAreCounted();
        rc = run("ac5", ac5Problems, [](Json& r) {
            editFormat(r, "score.musicxml", [](Json& f) { f["losses"]["velocity"] = "some"; });  // planted: not an integer
        });
    } else {
        std::printf("usage: mg2614_fidelity_check ac1|ac2|ac3|ac4|ac5\n");
    }
    if (rc == 2) return 2;
    if (rc != 0 || failures) {
        std::printf("mg2614_fidelity_check %s: %d FAIL\n", which.c_str(), failures);
        return 1;
    }
    std::printf("mg2614_fidelity_check %s: OK\n", which.c_str());
    return 0;
}
