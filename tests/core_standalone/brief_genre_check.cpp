// MG-4135 Qt-free check: the genre field of a brief accepts every style of the program's list (contracts/genre.md of
// specs/4135-mg-4135-brief-genre-field-all-styles). Each mode prints "brief_genre_check: OK" or "N failures".
//   brief_genre_check accepted   US1: every id of the list, in three letter cases, is accepted and its request plays it
//   brief_genre_check unknown    US2: an unknown style gives one issue naming it and every accepted id
//   brief_genre_check one-list   US3: the brief accepts exactly the list, in the genre profiles' order, ten presets first
//   brief_genre_check planted    the planted faults (today's list of ten, a refusal without the list, a second list
//                                missing one style) each make their check fail
#include "mg_test_main.h"

#include <cctype>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/composer/brief.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/song.h"

namespace {
using namespace mg;
int failures = 0;
bool quiet = false;
void check(bool ok, const std::string& what) {
    if (ok) return;
    if (!quiet) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
std::string capital(std::string s) {
    if (!s.empty()) s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])));
    return s;
}

// The issues of a brief file that names `genre`, read the way the program reads a file.
std::vector<composer::BriefIssue> issuesOf(const std::string& genre) {
    auto b = composer::parseBrief(R"({"schema": "mg.composer.brief/1", "prompt": "a song", "genre": ")" + genre + "\"}");
    if (!b.ok()) return {{"genre", b.error().code, b.error().message}};
    return composer::briefIssues(b.value());
}

using Accepts = std::function<bool(const std::string&)>;
using Refusal = std::function<std::vector<composer::BriefIssue>(const std::string&)>;
using List = std::function<std::vector<std::string>()>;

const Accepts realAccepts = [](const std::string& g) { return issuesOf(g).empty(); };
const Refusal realRefusal = [](const std::string& g) { return issuesOf(g); };
const List realList = [] { return gen::genreProfileIds(); };

// US1 (SC-001): each listed style, in three letter cases, is accepted; its request plays that style.
int accepted(const Accepts& accepts) {
    int refused = 0;
    const auto& ids = gen::genreProfileIds();
    check(ids.size() == 59, "the program lists 59 styles, got " + std::to_string(ids.size()));
    for (const auto& id : ids) {
        bool all = true;
        for (const auto& form : {id, upper(id), capital(id)}) {
            const bool ok = accepts(form);
            check(ok, "'" + form + "' is accepted");
            all = all && ok;
        }
        if (!all) ++refused;
        auto b = composer::parseBrief(R"({"schema": "mg.composer.brief/1", "prompt": "a song", "genre": ")" + upper(id) + "\"}");
        if (!b.ok() || !accepts(id)) continue;
        auto r = composer::requestFromBrief(b.value(), 1);
        check(r.ok() && r.value().preset == id, "the request of a '" + id + "' brief plays " + id + (r.ok() ? ", got " + r.value().preset : ": " + r.error().message));
    }
    return refused;
}

// US2 (SC-002): one issue, naming the style and every accepted id, separated by ", ".
void unknown(const Refusal& refusal) {
    std::string known;
    for (const auto& id : gen::genreProfileIds()) known += (known.empty() ? "" : ", ") + id;
    for (const std::string g : {"polka-trance", "Rock and roll", "jazz2"}) {
        const auto issues = refusal(g);
        check(issues.size() == 1, "'" + g + "' gives one issue, got " + std::to_string(issues.size()));
        if (issues.size() != 1) continue;
        check(issues[0].field == "genre" && issues[0].code == "composer.brief.genre", "'" + g + "' is a genre issue");
        check(issues[0].message == "'" + g + "' is not a known genre profile; known: " + known, "'" + g + "' names the style and every id: " + issues[0].message);
    }
    check(issuesOf("").size() == 1 && issuesOf("")[0].message == "Choose a genre or leave it unset.", "an empty genre keeps its own message");
}

// US3 (SC-003): the brief accepts exactly the list, which is the genre profiles' order with the ten presets first.
void oneList(const List& list, const Accepts& accepts) {
    const auto ids = list();
    const auto& profiles = gen::genreProfiles();
    check(ids.size() == profiles.size(), "the list has every genre profile: " + std::to_string(ids.size()) + " of " + std::to_string(profiles.size()));
    for (std::size_t i = 0; i < profiles.size(); ++i) {
        check(i < ids.size() && ids[i] == profiles[i].preset.id, "item " + std::to_string(i + 1) + " is " + profiles[i].preset.id);
        check(accepts(profiles[i].preset.id), "the brief accepts " + profiles[i].preset.id);
        check(gen::findPreset(profiles[i].preset.id).ok(), "the program plays " + profiles[i].preset.id);
    }
    const auto& presets = gen::genrePresets();
    for (std::size_t i = 0; i < presets.size(); ++i) check(i < ids.size() && ids[i] == presets[i].id, "preset " + presets[i].id + " is item " + std::to_string(i + 1));
    for (const std::string g : {"polka-trance", "rock music", "genre"}) check(!accepts(g), "the brief refuses '" + g + "', which is not in the list");
}

// The planted faults.
bool presetOnly(const std::string& g) {  // today's check: the ten historical presets
    std::string want = g;
    for (char& c : want) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (const auto& p : gen::genrePresets())
        if (p.id == want) return true;
    return false;
}

int plantedRefused = 0;

void runPlanted() {
    struct Plant {
        const char* name;
        std::function<void()> run;
    };
    const std::vector<Plant> plants = {
        {"today's list of ten", [] { plantedRefused = accepted(presetOnly); }},
        {"a refusal without the list", [] {
             unknown([](const std::string& g) { return std::vector<composer::BriefIssue>{{"genre", "composer.brief.genre", "'" + g + "' is not a known genre profile."}}; });
         }},
        {"a second list missing one style", [] {
             oneList([] { auto v = gen::genreProfileIds(); v.erase(v.begin() + 20); return v; }, realAccepts);
         }},
    };
    for (const auto& p : plants) {
        const int before = failures;
        quiet = true;
        p.run();
        quiet = false;
        const int caught = failures - before;
        failures = before;
        std::printf("planted %s: %d failing checks\n", p.name, caught);
        if (caught == 0) {
            std::printf("FAIL planted fault not caught: %s\n", p.name);
            ++failures;
        }
    }
    // SC-001: today's list of ten refuses at least 49 of the 59 styles.
    check(plantedRefused >= 49, "the planted list of ten refuses " + std::to_string(plantedRefused) + " styles, want at least 49");
}
}  // namespace

MG_TEST_MAIN_ARGS(brief_genre_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "accepted";
    if (mode == "accepted") {
        check(accepted(realAccepts) == 0, "every listed style is accepted");
    } else if (mode == "unknown") {
        unknown(realRefusal);
    } else if (mode == "one-list") {
        oneList(realList, realAccepts);
    } else if (mode == "planted") {
        runPlanted();
    } else {
        std::printf("brief_genre_check: unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (failures) { std::printf("brief_genre_check: %d failures\n", failures); return 1; }
    std::printf("brief_genre_check: OK\n");
    return 0;
}
