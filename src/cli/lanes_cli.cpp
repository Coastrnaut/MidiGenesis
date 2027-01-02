// midigenesis lanes: list, show, check, copy and change DAW lane layouts (MG-3539) and export a song onto the lanes of one
// (MG-3540). Offline; no command changes a song. Contracts: specs/3539-mg-3539-daw-lane-layout/contracts/layout-commands.md
// and specs/3540-mg-3540-lane-export/contracts/lane-export.md; the album form (MG-3542):
// specs/3542-mg-3542-album-layout/contracts/album-lanes.md. Exit codes (core/exit_codes.h): 0 ok, 2 usage,
// 3 file problem, 4 not JSON, 5 refused layout.
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/composer/song_text.h"
#include "midigenesis/core/daw_layout.h"
#include "midigenesis/core/exit_codes.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/lane_export.h"
#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/mgl/input_kind.h"
#include "option_table.h"
#include "command_usage.h"

using namespace mg;
namespace fs = std::filesystem;

void writeLanesUsage(std::ostream& os) {
    os << "usage:\n"
                 "  midigenesis lanes list [--dir DIR]   (the shipped layouts, and the layout files of a folder)\n"
                 "  midigenesis lanes show LAYOUT [--json]   (LAYOUT is a shipped name or a file)\n"
                 "  midigenesis lanes check FILE.json\n"
                 "  midigenesis lanes copy LAYOUT --out FILE.json [--name NAME] [--title TEXT] [--replace]\n"
                 "  midigenesis lanes set FILE.json --lane N [--name TEXT] [--description TEXT] [--roles A,B] [--drums A,B] [--words \"A,B\"] [--color #RRGGBB] [--range C1-E5]\n"
                 "                                  [--map 36=24,40=28:WORD] [--switches \"KEY:ARTICULATION:NAME:WORD,...\"]   (a new number adds a lane; none empties a value)\n"
                 "  midigenesis lanes remove FILE.json --lane N\n"
                 "  midigenesis lanes export SONG --layout LAYOUT (--out FILE.mid [--replace] | --dir DIR [--name NAME]) [--keep-empty] [--keep-sounds]\n"
                 "                                  [--exclude-muted] [--assign \"PART=LANE,...\"] [--report FILE.json] [--verbose]\n"
                 "      (one named track per lane. --out: one MIDI file; --dir: a folder with that file, one file per lane and tempo.mid. PART is a name or a number)\n"
                 "  midigenesis lanes album SONG [SONG ...] --layout LAYOUT --dir DIR [--assign \"PART=LANE,...\"] [--keep-sounds] [--exclude-muted] [--report FILE.json] [--verbose]\n"
                 "      (one MIDI file per song, \"01 Title.mid\", with every lane of the layout; all songs or none)\n"
                 "  A layout names the lanes of one DAW set, so that every song arrives on the same tracks. Keys are numbers or names; middle C is C4.\n";
}

namespace {

int lanesUsage() {
    writeLanesUsage(std::cout);
    return exitcode::kUsage;
}

int lanesFail(int code, const std::string& msg) {
    std::cerr << "error: " << msg << "\n";
    return code;
}
int lanesFail(const Error& e) {
    const bool file = e.code.rfind("io.", 0) == 0;
    const int code = file ? exitcode::kIo : e.code == "layout.json" ? exitcode::kParse : exitcode::kValidation;
    return lanesFail(code, "[" + e.code + "] " + e.message);
}

// The entries between `at`, without outer spaces.
std::vector<std::string> splitList(const std::string& text, char at) {
    std::vector<std::string> out;
    std::size_t from = 0;
    for (;;) {
        const std::size_t to = text.find(at, from);
        std::string part = text.substr(from, to == std::string::npos ? to : to - from);
        while (!part.empty() && part.front() == ' ') part.erase(part.begin());
        while (!part.empty() && part.back() == ' ') part.pop_back();
        out.push_back(part);
        if (to == std::string::npos) return out;
        from = to + 1;
    }
}

Result<exporter::LaneLayout> loadLayoutFile(const std::string& path) {
    auto bytes = midi::readFileBytes(path, exporter::kMaxLayoutBytes);
    if (!bytes.ok()) return bytes.error();
    return exporter::parseLayout(std::string(bytes.value().begin(), bytes.value().end()));
}
// A shipped name, or a file: anything with a dot or a slash is a file.
Result<exporter::LaneLayout> loadLayout(const std::string& nameOrFile) {
    if (nameOrFile.find_first_of("./\\") == std::string::npos) return exporter::shippedLayout(nameOrFile);
    return loadLayoutFile(nameOrFile);
}

Status writeText(const std::string& path, const std::string& text) {
    return midi::writeFileAtomic(path, std::vector<std::uint8_t>(text.begin(), text.end()));
}

std::string joined(const std::vector<std::string>& list) {
    std::string s;
    for (const auto& x : list) s += (s.empty() ? "" : ", ") + x;
    return s;
}

void printLane(const exporter::Lane& lane) {
    std::cout << exporter::laneTrackName(lane.number, lane.name);
    std::vector<std::string> roles, map, switches;
    for (const TrackRole r : lane.roles) roles.push_back(roleName(r));
    for (const auto& m : lane.noteMap) map.push_back(std::to_string(m.from) + "=" + std::to_string(m.to) + (m.word.empty() ? "" : " (word " + m.word + ")"));
    for (const auto& k : lane.keySwitches)
        switches.push_back(exporter::keyName(k.key, 4) + " " + k.name + " (" + (k.articulation ? exporter::articulationName(*k.articulation) : "word " + k.word) + ")");
    const auto show = [](const char* label, const std::string& value) { if (!value.empty()) std::cout << " | " << label << ": " << value; };
    show("for", lane.description);
    show("roles", joined(roles));
    show("drums", joined(lane.drums));
    show("words", joined(lane.words));
    show("color", lane.color);
    if (lane.range) show("range", exporter::keyName(lane.range->first, 4) + "-" + exporter::keyName(lane.range->second, 4));
    show("map", joined(map));
    show("key switches", joined(switches));
    std::cout << "\n";
}

int cmdList(const cli::ParsedOptions& p) {
    if (!p.positional.empty()) return lanesFail(exitcode::kUsage, "list takes no argument");
    for (const auto& name : exporter::shippedLayoutNames()) {
        const auto l = exporter::shippedLayout(name).value();
        std::cout << l.name << "\t" << l.lanes.size() << " lanes\t" << l.title << "\tshipped\n";
    }
    if (!p.values.count("dir")) return exitcode::kOk;
    std::error_code ec;
    std::vector<std::string> files;
    for (fs::directory_iterator it(pathFromUtf8(p.values.at("dir")), ec), end; !ec && it != end; it.increment(ec))
        if (it->path().extension() == ".json") files.push_back(pathToUtf8(it->path()));
    if (ec) return lanesFail(exitcode::kIo, "cannot read the folder " + p.values.at("dir"));
    std::sort(files.begin(), files.end());
    int other = 0;
    for (const auto& file : files) {
        const auto l = loadLayoutFile(file);
        if (l.ok()) std::cout << l.value().name << "\t" << l.value().lanes.size() << " lanes\t" << l.value().title << "\t" << file << "\n";
        else ++other;
    }
    if (other > 0) std::cout << other << " other JSON files in the folder are no valid layouts (lanes check FILE says why)\n";
    return exitcode::kOk;
}

int cmdShow(const cli::ParsedOptions& p) {
    if (p.positional.size() != 1) return lanesFail(exitcode::kUsage, "show needs one layout name or file");
    const auto l = loadLayout(p.positional[0]);
    if (!l.ok()) return lanesFail(l.error());
    if (p.flags.count("json")) {
        std::cout << exporter::layoutText(l.value());
        return exitcode::kOk;
    }
    std::cout << l.value().name << ": " << l.value().title << ", " << l.value().lanes.size() << " lanes\n";
    for (const auto& lane : l.value().lanes) printLane(lane);
    return exitcode::kOk;
}

int cmdCheck(const cli::ParsedOptions& p) {
    if (p.positional.size() != 1) return lanesFail(exitcode::kUsage, "check needs one layout file");
    const auto l = loadLayoutFile(p.positional[0]);
    if (!l.ok()) return lanesFail(l.error());
    const auto warnings = exporter::layoutWarnings(l.value());
    for (const auto& w : warnings) std::cout << "warning: " << w << "\n";
    std::cout << "valid " << l.value().name << " lanes=" << l.value().lanes.size() << " warnings=" << warnings.size() << "\n";
    return exitcode::kOk;
}

int cmdCopy(const cli::ParsedOptions& p) {
    if (p.positional.size() != 1 || !p.values.count("out")) return lanesFail(exitcode::kUsage, "copy needs one layout and --out FILE.json");
    auto l = loadLayout(p.positional[0]);
    if (!l.ok()) return lanesFail(l.error());
    if (p.values.count("name")) l.value().name = p.values.at("name");
    if (p.values.count("title")) l.value().title = p.values.at("title");
    if (auto st = exporter::checkLayout(l.value()); !st.ok()) return lanesFail(st.error());
    const std::string out = p.values.at("out");
    std::error_code ec;
    if (fs::is_regular_file(pathFromUtf8(p.positional[0]), ec))  // MG-4870: --replace never writes over the layout that is read
        if (const auto why = fileClash(out, {p.positional[0]}, out + " is the layout itself; choose another file"); !why.empty()) return lanesFail(exitcode::kIo, why);
    if (fs::exists(pathFromUtf8(out), ec) && !p.flags.count("replace")) return lanesFail(exitcode::kIo, out + " exists; --replace writes over it");
    if (auto st = writeText(out, exporter::layoutText(l.value())); !st.ok()) return lanesFail(exitcode::kIo, st.error().message);
    std::cout << "wrote " << out << " name=" << l.value().name << " lanes=" << l.value().lanes.size() << "\n";
    return exitcode::kOk;
}

std::optional<int> laneNumber(const std::string& text) {
    if (text.empty() || text.size() > 2 || text.find_first_not_of("0123456789") != std::string::npos) return std::nullopt;
    return std::stoi(text);
}
std::optional<int> laneOption(const cli::ParsedOptions& p) {
    const auto it = p.values.find("lane");
    return it == p.values.end() ? std::nullopt : laneNumber(it->second);
}

Status badValue(const std::string& option, const std::string& value, const std::string& form) {
    return Status::fail("layout.option", "--" + option + " '" + value + "' is not " + form);
}

Result<exporter::LaneKeySwitch> keySwitchFromText(const std::string& text) {
    auto field = splitList(text, ':');  // key, articulation, name, word
    const auto key = exporter::parseKey(field[0]);
    if (!key || field.size() > 4) return badValue("switches", text, "KEY:ARTICULATION:NAME:WORD").error();
    field.resize(4);
    exporter::LaneKeySwitch k;
    k.key = *key;
    for (int i = 0; i < exporter::kArticulationCount; ++i)
        if (exporter::articulationName(static_cast<Articulation>(i)) == field[1]) k.articulation = static_cast<Articulation>(i);
    if (!field[1].empty() && !k.articulation) return badValue("switches", field[1], "an articulation (normal, staccato, legato, accent, tenuto, marcato)").error();
    k.name = field[2];
    k.word = field[3];
    return k;
}

// Puts the given options into `lane`; a value whose option is not given stays. "none" empties a value.
Status applyOptions(const cli::ParsedOptions& p, exporter::Lane& lane) {
    const auto given = [&p](const char* option) -> const std::string* {
        const auto it = p.values.find(option);
        return it == p.values.end() ? nullptr : &it->second;
    };
    const auto items = [](const std::string& v) { return v == "none" ? std::vector<std::string>{} : splitList(v, ','); };
    if (const auto* v = given("name")) lane.name = *v;
    if (const auto* v = given("description")) lane.description = *v == "none" ? std::string() : *v;
    if (const auto* v = given("color")) lane.color = *v == "none" ? std::string() : *v;
    if (const auto* v = given("words")) lane.words = items(*v);
    if (const auto* v = given("drums")) lane.drums = items(*v);
    if (const auto* v = given("roles")) {
        lane.roles.clear();
        for (const auto& name : items(*v)) {
            auto role = roleFromName(name);
            if (!role.ok()) return Status::fail("layout.roles", "lane " + std::to_string(lane.number) + " \"" + lane.name + "\", roles: " + exporter::unknownLaneRole(name));
            lane.roles.push_back(role.value());
        }
    }
    if (const auto* v = given("range")) {
        lane.range = exporter::parseKeyRange(*v);
        if (!lane.range && *v != "none") return badValue("range", *v, "two keys such as C1-E5");
    }
    if (const auto* v = given("map")) {
        lane.noteMap.clear();
        for (const auto& item : items(*v)) {
            const auto wordAt = std::min(item.find(':'), item.size());
            const auto pair = splitList(item.substr(0, wordAt), '=');
            const auto from = exporter::parseKey(pair.front()), to = exporter::parseKey(pair.back());
            if (pair.size() != 2 || !from || !to) return badValue("map", item, "a pair of keys such as 36=24, or 40=28:mute for parts with that word");
            lane.noteMap.push_back({*from, *to, wordAt < item.size() ? item.substr(wordAt + 1) : std::string()});
        }
    }
    if (const auto* v = given("switches")) {
        lane.keySwitches.clear();
        for (const auto& item : items(*v)) {
            auto k = keySwitchFromText(item);
            if (!k.ok()) return k.error();
            lane.keySwitches.push_back(k.value());
        }
    }
    return okStatus();
}

// Writes a changed layout back; an invalid change is refused and the file keeps its bytes.
int saveChanged(const std::string& file, exporter::LaneLayout& l, const std::string& what) {
    std::stable_sort(l.lanes.begin(), l.lanes.end(), [](const exporter::Lane& a, const exporter::Lane& b) { return a.number < b.number; });
    if (auto st = exporter::checkLayout(l); !st.ok()) return lanesFail(st.error());
    if (auto st = writeText(file, exporter::layoutText(l)); !st.ok()) return lanesFail(exitcode::kIo, st.error().message);
    for (const auto& w : exporter::layoutWarnings(l)) std::cout << "warning: " << w << "\n";
    std::cout << what << " in " << file << " lanes=" << l.lanes.size() << "\n";
    return exitcode::kOk;
}

int cmdSet(const cli::ParsedOptions& p) {
    const auto number = laneOption(p);
    if (p.positional.size() != 1 || !number) return lanesFail(exitcode::kUsage, "set needs one layout file and --lane with a number from 1 to 99");
    if (p.values.size() < 2) return lanesFail(exitcode::kUsage, "set needs at least one value to change, for example --name or --range");
    auto l = loadLayoutFile(p.positional[0]);
    if (!l.ok()) return lanesFail(l.error());
    auto& lanes = l.value().lanes;
    auto it = std::find_if(lanes.begin(), lanes.end(), [&](const exporter::Lane& x) { return x.number == *number; });
    const bool isNew = it == lanes.end();
    if (isNew) {
        if (!p.values.count("name")) return lanesFail(exitcode::kUsage, "there is no lane " + std::to_string(*number) + " yet; a new lane needs --name");
        lanes.emplace_back();
        it = std::prev(lanes.end());
        it->number = *number;
    }
    if (auto st = applyOptions(p, *it); !st.ok()) return lanesFail(st.error());
    return saveChanged(p.positional[0], l.value(), (isNew ? "added lane " : "changed lane ") + std::to_string(*number));
}

int cmdRemove(const cli::ParsedOptions& p) {
    const auto number = laneOption(p);
    if (p.positional.size() != 1 || !number) return lanesFail(exitcode::kUsage, "remove needs one layout file and --lane with a number from 1 to 99");
    auto l = loadLayoutFile(p.positional[0]);
    if (!l.ok()) return lanesFail(l.error());
    if (!l.value().find(*number)) return lanesFail(exitcode::kValidation, "[layout.number] there is no lane " + std::to_string(*number));
    std::erase_if(l.value().lanes, [&](const exporter::Lane& x) { return x.number == *number; });
    return saveChanged(p.positional[0], l.value(), "removed lane " + std::to_string(*number));
}

// ---------------- export (MG-3540) ----------------
Result<Composition> loadSong(const std::string& path) {
    // MG-2238: a plan given as the song is refused by its content; every other input keeps its branch.
    if (const auto kind = mgl::classifyFile(path); kind == mgl::InputKind::MglText || kind == mgl::InputKind::MglJson)
        return Result<Composition>::fail(mgl::kInputMglPlanCode, mgl::kInputMglPlanMessage);
    if (path.size() > 7 && path.substr(path.size() - 7) == ".mgproj") return loadProject(path);
    if (songtext::isSongTextPath(path)) return songtext::loadScore(path, std::cerr);  // MG-3545
    if (exporter::isScorePath(path)) return exporter::loadScoreFile(path, std::cerr);     // MG-1603
    auto opened = midi::openSongFile(path);  // MG-2234: roles and title as everywhere a person opens a MIDI file
    if (!opened.ok()) return opened.error();
    midi::writeImportLines(opened->report, std::cerr);  // MG-4163: losses as "lost:", tempo notes grouped, as analyze
    return std::move(opened).take().song;
}

// Why `path` must not be written, or empty. `read` are the files the export reads (the song, the layout).
std::string pathProblem(const std::string& path, const std::vector<std::string>& read, bool replace, bool mayReplace) {
    const fs::path file = pathFromUtf8(path);
    for (const auto& r : read)
        if (const auto why = fileClash(path, {r}, path + " is the song itself or the layout; choose another file"); !why.empty()) return why;
    std::error_code ec;
    if (fs::is_directory(file, ec)) return path + " is a folder";
    if (fs::exists(file, ec) && !replace) return path + (mayReplace ? " exists; --replace writes over it" : " exists and is not written over; choose another name");
    const fs::path parent = file.parent_path();
    if (!parent.empty() && !fs::is_directory(parent, ec)) return "the folder of " + path + " does not exist";
    return {};
}

// The music that was written: its file or folder, the song file's hash and what the MIDI format could not hold.
struct WrittenLanes {
    std::string where, sha, songFile;
    midi::SmfExportReport midiReport;
};

Status writeLaneFile(const exporter::LaneSong& lanes, const std::string& out, WrittenLanes& done) {
    const auto built = exporter::buildProductionSmf(lanes.song, exporter::laneProductionOptions(lanes));
    if (!built.ok()) return built.error();
    const auto bytes = midi::writeSmf(built.value().song);
    if (auto st = midi::writeFileAtomic(out, bytes); !st.ok()) return st;
    done = {out, sha256Hex(bytes), out, built.value().midiReport};
    return okStatus();
}

Status writeLaneFolder(const exporter::LaneSong& lanes, const std::string& dir, const std::string& name, WrittenLanes& done) {
    auto options = exporter::laneProductionOptions(lanes);
    options.name = name;
    options.createFolders = true;
    const auto r = exporter::exportProductionMidi(lanes.song, dir, options);
    if (!r.ok()) return r.error();
    done = {r.value().directory, r.value().songSha256, r.value().files.front(), r.value().midiReport};
    return okStatus();
}

int writeFailed(const Error& e) {
    const bool file = e.code == "production.exists" || e.code == "production.no_parent" || e.code == "production.io" || e.code.rfind("io.", 0) == 0;
    return lanesFail(file ? exitcode::kIo : exitcode::kValidation, "[" + e.code + "] " + e.message);
}

std::string optionValue(const cli::ParsedOptions& p, const char* option) {
    const auto it = p.values.find(option);
    return it == p.values.end() ? std::string() : it->second;
}

int cmdExport(const cli::ParsedOptions& p) {
    const auto value = [&p](const char* option) { return optionValue(p, option); };
    const std::string out = value("out");
    const std::string dir = value("dir");
    if (p.positional.size() != 1 || value("layout").empty() || out.empty() == dir.empty())
        return lanesFail(exitcode::kUsage, "export needs one song, --layout and either --out FILE.mid or --dir DIR");
    const bool replace = p.flags.count("replace") > 0;
    if (!dir.empty() && replace) return lanesFail(exitcode::kUsage, "--replace belongs to --out; a folder is never written over");
    if (!out.empty() && p.values.count("name")) return lanesFail(exitcode::kUsage, "--name belongs to --dir; with --out the file has its name");
    const auto layout = loadLayout(value("layout"));
    if (!layout.ok()) return lanesFail(layout.error());
    const auto song = loadSong(p.positional[0]);
    if (!song.ok()) return lanesFail(song.error().code.rfind("io.", 0) == 0 ? exitcode::kIo : exitcode::kParse, song.error().message);

    exporter::LaneOptions options;
    options.keepEmpty = p.flags.count("keep-empty") > 0;
    options.keepSounds = p.flags.count("keep-sounds") > 0;
    options.excludeMuted = p.flags.count("exclude-muted") > 0;
    if (p.values.count("assign")) {
        auto assign = exporter::parseLaneAssignments(value("assign"));
        if (!assign.ok()) return lanesFail(assign.error());
        options.assign = std::move(assign.value());
    }
    const auto lanes = exporter::buildLaneSong(song.value(), layout.value(), options);
    if (!lanes.ok()) return lanesFail(lanes.error());

    // Every path is checked before the first file is written.
    const std::string report = value("report");
    std::vector<std::string> read{p.positional[0]};
    if (value("layout").find_first_of("./\\") != std::string::npos) read.push_back(value("layout"));
    for (const auto& path : {out, report})
        if (const std::string problem = path.empty() ? path : pathProblem(path, read, replace, dir.empty()); !problem.empty()) return lanesFail(exitcode::kIo, problem);
    if (!out.empty() && !report.empty())
        if (const auto why = fileClash(report, {out}, "--out and --report name the same file"); !why.empty()) return lanesFail(exitcode::kIo, why);

    // The music comes last: then a file that --replace writes over never has to be put back.
    WrittenLanes done;
    const auto music = [&] { return dir.empty() ? writeLaneFile(lanes.value(), out, done) : writeLaneFolder(lanes.value(), dir, value("name"), done); };
    const Status st = report.empty() ? music() : exporter::writeReportThenMusic(report, exporter::laneReportJson(lanes.value()).dump(1) + "\n", music);
    if (!st.ok()) return writeFailed(st.error());
    exporter::printMidiExportReport(std::cerr, done.songFile, done.midiReport);
    for (const auto& line : exporter::laneReportLines(lanes.value(), p.flags.count("verbose") > 0)) std::cout << line << "\n";
    if (!p.flags.count("verbose") && !p.values.count("report")) std::cout << "every part and lane: --verbose, or --report FILE.json\n";
    int extra = 0;
    for (const auto& l : lanes.value().lanes) extra += l.extra ? 1 : 0;
    const int tracks = static_cast<int>(lanes.value().song.tracks.size());
    std::cout << "lanes-export " << done.where << " layout=" << layout.value().name << " tracks=" << tracks << " lanes=" << tracks - extra << " extra=" << extra
              << " notes=" << lanes.value().notesOut << " doubled=" << lanes.value().doubled << " song_sha256=" << done.sha << "\n";
    return exitcode::kOk;
}

int cmdAlbum(const cli::ParsedOptions& p) {
    const std::string dir = optionValue(p, "dir"), report = optionValue(p, "report"), layoutName = optionValue(p, "layout");
    if (p.positional.empty() || layoutName.empty() || dir.empty()) return lanesFail(exitcode::kUsage, "album needs the songs in album order, --layout and --dir DIR");
    if (auto st = exporter::checkLaneAlbumSize(p.positional.size()); !st.ok()) return lanesFail(st.error());  // before any song is read
    const auto layout = loadLayout(layoutName);
    if (!layout.ok()) return lanesFail(layout.error());
    exporter::LaneOptions options;
    options.keepSounds = p.flags.count("keep-sounds") > 0;
    options.excludeMuted = p.flags.count("exclude-muted") > 0;
    if (p.values.count("assign")) {
        auto assign = exporter::parseLaneAssignments(optionValue(p, "assign"));
        if (!assign.ok()) return lanesFail(assign.error());
        options.assign = std::move(assign.value());
    }
    std::vector<Composition> songs;
    std::vector<exporter::LaneAlbumSong> list;
    songs.reserve(p.positional.size());
    for (const auto& path : p.positional) {
        auto song = loadSong(path);
        if (!song.ok()) return lanesFail(song.error().code.rfind("io.", 0) == 0 ? exitcode::kIo : exitcode::kParse, path + ": " + song.error().message);
        songs.push_back(std::move(song.value()));
        list.push_back({songs.back().title.empty() ? pathToUtf8(pathFromUtf8(path).stem()) : songs.back().title, &songs.back()});
    }
    const auto files = exporter::buildLaneAlbum(list, layout.value(), options);
    if (!files.ok()) return lanesFail(files.error());

    // From here on every failure takes back what this command has made.
    std::error_code ec;
    const fs::path folder = pathFromUtf8(dir);
    const bool made = fs::create_directory(folder, ec);
    if (!fs::is_directory(folder, ec)) return lanesFail(exitcode::kIo, dir + " is no folder and cannot be made");
    std::vector<std::string> written;
    const auto undo = [&](const std::string& why) {
        std::error_code ignored;
        std::string left;
        for (const auto& w : written)
            if (!fs::remove(pathFromUtf8(w), ignored) && fs::exists(pathFromUtf8(w), ignored)) left += (left.empty() ? "" : ", ") + w;
        if (made) fs::remove(folder, ignored);
        return lanesFail(exitcode::kIo, why + (left.empty() ? "; no file was written" : "; these files could not be removed again: " + left));
    };
    std::vector<std::string> read = p.positional, paths;
    if (layoutName.find_first_of("./\\") != std::string::npos) read.push_back(layoutName);
    for (const auto& f : files.value()) paths.push_back(pathToUtf8(folder / pathFromUtf8(f.name)));
    if (!report.empty())
        for (const auto& path : paths)
            if (const auto why = fileClash(report, {path}, "--report names a song of the album"); !why.empty()) return undo(why);
    if (!report.empty()) paths.push_back(report);
    for (const auto& path : paths)
        if (const std::string problem = pathProblem(path, read, false, false); !problem.empty()) return undo(problem);
    for (std::size_t i = 0; i < files.value().size(); ++i) {
        const auto st = midi::writeFileAtomic(paths[i], files.value()[i].bytes);
        if (st.ok() || st.error().code == "io.folder_flush") written.push_back(paths[i]);  // the second: in place, but not confirmed by the disk
        if (!st.ok()) return undo(st.error().message);
    }
    if (!report.empty())
        if (auto st = writeText(report, exporter::laneAlbumReportJson(layout.value(), files.value()).dump(1) + "\n"); !st.ok()) return undo(st.error().message);

    for (const auto& f : files.value()) {
        exporter::printMidiExportReport(std::cerr, f.name, f.midiReport);
        const auto extra = std::count_if(f.lanes.lanes.begin(), f.lanes.lanes.end(), [](const exporter::LaneTrack& l) { return l.extra; });
        std::cout << f.name << " tracks=" << f.lanes.song.tracks.size() << " extra=" << extra << " notes=" << f.lanes.notesOut << " doubled=" << f.lanes.doubled
                  << " sha256=" << f.sha256 << "\n";
        for (const auto& line : exporter::laneReportLines(f.lanes, p.flags.count("verbose") > 0)) std::cout << "  " << line << "\n";
    }
    const auto different = exporter::laneAlbumDifferences(files.value());
    for (const auto& line : different) std::cout << line << "\n";
    if (!different.empty()) std::cout << "put a name on one lane in every song with --assign \"PART=LANE\"\n";
    std::cout << "lanes-album " << dir << " layout=" << layout.value().name << " songs=" << files.value().size() << " lanes=" << layout.value().lanes.size() << "\n";
    return exitcode::kOk;
}

}  // namespace

int runLanesCommand(int argc, char** argv) {
    if (argc < 3) return lanesUsage();
    const std::string sub = argv[2];
    static const std::map<std::string, cli::OptionTable> tables = {
        {"list", {{"dir"}, {}}},
        {"show", {{}, {"json"}}},
        {"check", {{}, {}}},
        {"copy", {{"out", "name", "title"}, {"replace"}}},
        {"set", {{"lane", "name", "description", "roles", "drums", "words", "color", "range", "map", "switches"}, {}}},
        {"remove", {{"lane"}, {}}},
        {"export", {{"layout", "out", "dir", "name", "assign", "report"}, {"keep-empty", "keep-sounds", "exclude-muted", "replace", "verbose"}}},
        {"album", {{"layout", "dir", "assign", "report"}, {"keep-sounds", "exclude-muted", "verbose"}}},
    };
    const auto t = tables.find(sub);
    if (t == tables.end()) return sub == "--help" || sub == "help" ? lanesUsage() : lanesFail(exitcode::kUsage, "unknown lanes subcommand '" + sub + "' (run midigenesis lanes for the list)");
    const auto p = cli::parseOptions(std::vector<std::string>(argv, argv + argc), 3, t->second, "lanes " + sub);
    if (!p.error.empty()) return lanesFail(exitcode::kUsage, p.error + " (run midigenesis lanes for the usage)");
    if (p.help) return lanesUsage();
    if (sub == "list") return cmdList(p);
    if (sub == "show") return cmdShow(p);
    if (sub == "check") return cmdCheck(p);
    if (sub == "copy") return cmdCopy(p);
    if (sub == "set") return cmdSet(p);
    if (sub == "export") return cmdExport(p);
    if (sub == "album") return cmdAlbum(p);
    return cmdRemove(p);
}
