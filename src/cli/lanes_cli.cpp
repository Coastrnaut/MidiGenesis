// midigenesis lanes (MG-3539): list, show, check, copy and change DAW lane layouts. Offline; no command changes a song.
// Contract: specs/3539-mg-3539-daw-lane-layout/contracts/layout-commands.md. Exit codes (core/exit_codes.h): 0 ok, 2 usage,
// 3 file problem, 4 not JSON, 5 refused layout.
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/exit_codes.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/export/daw_layout.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/smf.h"
#include "option_table.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {

int lanesUsage() {
    std::cout << "usage:\n"
                 "  midigenesis lanes list [--dir DIR]   (the shipped layouts, and the layout files of a folder)\n"
                 "  midigenesis lanes show LAYOUT [--json]   (LAYOUT is a shipped name or a file)\n"
                 "  midigenesis lanes check FILE.json\n"
                 "  midigenesis lanes copy LAYOUT --out FILE.json [--name NAME] [--title TEXT] [--replace]\n"
                 "  midigenesis lanes set FILE.json --lane N [--name TEXT] [--roles A,B] [--drums A,B] [--words \"A,B\"] [--color #RRGGBB] [--range C1-E5]\n"
                 "                                  [--map 36=24,38=26] [--switches \"KEY:ARTICULATION:NAME:WORD,...\"]   (a new number adds a lane; none empties a value)\n"
                 "  midigenesis lanes remove FILE.json --lane N\n"
                 "  A layout names the lanes of one DAW set, so that every song arrives on the same tracks. Keys are numbers or names; middle C is C4.\n";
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
    for (const auto& [from, to] : lane.noteMap) map.push_back(std::to_string(from) + "=" + std::to_string(to));
    for (const auto& k : lane.keySwitches)
        switches.push_back(exporter::keyName(k.key, 4) + " " + k.name + " (" + (k.articulation ? exporter::articulationName(*k.articulation) : "word " + k.word) + ")");
    const auto show = [](const char* label, const std::string& value) { if (!value.empty()) std::cout << " | " << label << ": " << value; };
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
    if (const auto* v = given("color")) lane.color = *v == "none" ? std::string() : *v;
    if (const auto* v = given("words")) lane.words = items(*v);
    if (const auto* v = given("drums")) lane.drums = items(*v);
    if (const auto* v = given("roles")) {
        lane.roles.clear();
        for (const auto& name : items(*v)) {
            auto role = roleFromName(name);
            if (!role.ok()) return role.error();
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
            const auto pair = splitList(item, '=');
            const auto from = exporter::parseKey(pair.front()), to = exporter::parseKey(pair.back());
            if (pair.size() != 2 || !from || !to) return badValue("map", item, "a pair of keys such as 36=24");
            lane.noteMap.emplace_back(*from, *to);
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

}  // namespace

int runLanesCommand(int argc, char** argv) {
    if (argc < 3) return lanesUsage();
    const std::string sub = argv[2];
    static const std::map<std::string, cli::OptionTable> tables = {
        {"list", {{"dir"}, {}}},
        {"show", {{}, {"json"}}},
        {"check", {{}, {}}},
        {"copy", {{"out", "name", "title"}, {"replace"}}},
        {"set", {{"lane", "name", "roles", "drums", "words", "color", "range", "map", "switches"}, {}}},
        {"remove", {{"lane"}, {}}},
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
    return cmdRemove(p);
}
