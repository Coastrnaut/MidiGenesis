// MG-4149 ai.name_list: the person's private list of artist, band and song names. Where the file lies, what counts as a list,
// which files are an error (never an empty list), and that a refusal tells the AI no other name of the list. Every name is
// invented. Qt-free, offline, nothing is sent. Usage: name_list_check WORK_DIR
#include "mg_test_main.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <share.h>
#endif

#include "midigenesis/core/fs.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_artist_scan.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/name_list.h"

using namespace mg;
namespace fs = std::filesystem;
using Names = std::vector<std::string>;

#define NL_CHECK(x) do { if (!(x)) { std::printf("name_list_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

void setEnv(const char* name, const std::string& value) {
#ifdef _WIN32
    _putenv_s(name, value.c_str());
#else
    setenv(name, value.c_str(), 1);
#endif
}

void write(const fs::path& path, const std::string& bytes) {
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary | std::ios::trunc) << bytes;
}

bool holds(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

// Reading the list ends with the one error, and its message names the file and the cause.
bool refused(const fs::path& path, const std::string& cause) {
    const auto r = ws::readNameList();
    if (r.ok()) {
        std::printf("name_list_check: %s was read as a list of %zu names\n", pathToUtf8(path).c_str(), r.value().names.size());
        return false;
    }
    std::printf("name_list_check: %s\n", r.error().message.c_str());
    return r.error().code == ws::kNameListUnreadable && holds(r.error().message, pathToUtf8(path)) && holds(r.error().message, cause);
}

std::string planText(const std::string& title) {
    return "MGL 1\nCOMPOSITION \"" + title + "\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\nSECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }\n"
           "SECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }\nHARMONY main { Am | F | C | G }\n"
           "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";
}

}  // namespace

MG_TEST_MAIN_ARGS(name_list_check, int argc, char** argv) {
    if (argc != 2) {
        std::printf("usage: name_list_check WORK_DIR\n");
        return 2;
    }
    const fs::path work = fs::absolute(pathFromUtf8(argv[1]));
    fs::remove_all(work);
    fs::create_directories(work);

    // The usual place: no file is no list and no message.
    setEnv("APPDATA", pathToUtf8(work / "appdata"));
    setEnv(ws::kNameListEnv, "");
    NL_CHECK(ws::userSettingsFolder() == work / "appdata" / "MidiGenesis");
    auto none = ws::readNameList();
    NL_CHECK(none.ok() && !none.value().present && none.value().names.empty());
    write(work / "appdata" / "MidiGenesis" / ws::kNameListFileName, "Zorblax Quintet\n");
    auto usual = ws::readNameList();
    NL_CHECK(usual.ok() && usual.value().present && usual.value().names == Names{"Zorblax Quintet"});

    // The environment names another file, or none; it must be there.
    const fs::path named = work / "named" / "my names.txt";
    write(named, "Quib Ferro\n");
    setEnv(ws::kNameListEnv, pathToUtf8(named));
    auto other = ws::readNameList();
    NL_CHECK(other.ok() && other.value().names == Names{"Quib Ferro"});
    setEnv(ws::kNameListEnv, ws::kNameListEnvNone);
    auto off = ws::readNameList();
    NL_CHECK(off.ok() && !off.value().present && off.value().names.empty());
    setEnv(ws::kNameListEnv, pathToUtf8(work / "named" / "gone.txt"));
    NL_CHECK(refused(work / "named" / "gone.txt", "it is not there"));

    // A window with its own settings file: only the place beside it counts, whatever the environment says.
    const std::string settings = pathToUtf8(work / "window" / "settings.ini");
    auto noneBeside = ws::readNameList(settings);
    NL_CHECK(noneBeside.ok() && !noneBeside.value().present);
    write(work / "window" / ws::kNameListFileName, "Mondrake Vile\n");
    auto beside = ws::readNameList(settings);
    NL_CHECK(beside.ok() && beside.value().names == Names{"Mondrake Vile"});

    // What a line may hold. The mark at the start belongs to no name; a name of one character is left out.
    setEnv(ws::kNameListEnv, pathToUtf8(named));
    write(named, "\xEF\xBB\xBFZorblax Quintet\r\n# a remark\r\n\r\n  Quib Ferro  \r\nX\r\n\xC3\x89\r\n\xC3\x89t\r\n");
    auto lines = ws::readNameList();
    NL_CHECK(lines.ok() && lines.value().names == (Names{"Zorblax Quintet", "Quib Ferro", "\xC3\x89t"}));
    write(named, "# only a remark\n");
    auto remarks = ws::readNameList();
    NL_CHECK(remarks.ok() && remarks.value().present && remarks.value().names.empty());
    write(named, "");
    auto empty = ws::readNameList();
    NL_CHECK(empty.ok() && empty.value().present && empty.value().names.empty());

    // 256 KiB is read; one byte more is an error.
    const auto limit = static_cast<std::size_t>(ws::kMaxNameListBytes);
    write(named, "Quib Ferro\n#" + std::string(limit - 12, 'x'));
    NL_CHECK(fs::file_size(named) == ws::kMaxNameListBytes);
    auto full = ws::readNameList();
    NL_CHECK(full.ok() && full.value().names == Names{"Quib Ferro"});
    write(named, "Quib Ferro\n#" + std::string(limit - 11, 'x'));
    NL_CHECK(refused(named, "larger than 256 KiB"));

    // Not plain UTF-8 text: UTF-16 with and without its mark, and Latin-1.
    write(named, std::string("\xFF\xFEQ\0u\0i\0b\0", 10));
    NL_CHECK(refused(named, "not plain UTF-8 text"));
    write(named, std::string("Q\0u\0i\0b\0", 8));
    NL_CHECK(refused(named, "not plain UTF-8 text"));
    write(named, "Quib Ferr\xF3\n");
    NL_CHECK(refused(named, "not plain UTF-8 text"));

    // A folder, and a file that another program holds or that may not be read.
    fs::create_directories(work / "folder");
    setEnv(ws::kNameListEnv, pathToUtf8(work / "folder"));
    NL_CHECK(refused(work / "folder", "it is not a file"));
    const fs::path locked = work / "named" / "locked.txt";
    write(locked, "Quib Ferro\n");
    setEnv(ws::kNameListEnv, pathToUtf8(locked));
#ifdef _WIN32
    std::FILE* held = _wfsopen(locked.c_str(), L"rb", _SH_DENYRW);
    NL_CHECK(held != nullptr);
    const bool lockedRefused = refused(locked, "it cannot be opened");
    std::fclose(held);
    NL_CHECK(lockedRefused);
#else
    fs::permissions(locked, fs::perms::none);
    const bool readableAnyway = std::ifstream(locked).good();  // an administrator may read every file
    const bool lockedRefused = readableAnyway || refused(locked, "it cannot be opened");
    fs::permissions(locked, fs::perms::owner_all);
    NL_CHECK(lockedRefused);
#endif

    // Privacy: the request that sends the reasons back to the AI, and the refusal, hold no other name of the list.
    const Names list = {"Zorblax Quintet", "Quib Ferro", "Mondrake Vile"};
    orch::PlanDraft base = orch::defaultPlanDraft();
    base.brief.prompt = "A calm evening song.";
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "name-list", ids).take();
    orch::SongSessionPlanner planner(song, ids);
    planner.setArtistDenyList(list);
    const ai::ScriptedModelProvider scripted("scripted-planner", ai::claudeCapabilities(), {});
    auto begun = planner.begin(base, "brief-hash", orch::labelOf(scripted));
    NL_CHECK(begun.ok());
    orch::PlanAsk ask = std::move(begun).take();
    ai::StructuredResponse answer;
    answer.ok = true;
    answer.isMock = true;
    answer.stopReason = ai::StopReason::EndTurn;
    answer.text = "```mgl\n" + planText("Zorblax Quintet tribute") + "```";
    std::string sent = ask.request.system;
    for (const auto& t : ask.request.turns) sent += t.text;
    NL_CHECK(!holds(sent, list[0]) && !holds(sent, list[1]) && !holds(sent, list[2]));
    auto repair = planner.receive(ask, answer);
    NL_CHECK(repair.ok() && repair.value().status == orch::LlmPlanStatus::NeedsRepair);
    sent = ask.request.system;
    for (const auto& t : ask.request.turns) sent += t.text;
    NL_CHECK(holds(sent, orch::kPlanArtistReferenceCode) && holds(sent, list[0]));  // the AI's own words come back to it
    NL_CHECK(!holds(sent, list[1]) && !holds(sent, list[2]));
    auto last = planner.receive(ask, answer);
    NL_CHECK(last.ok() && last.value().status == orch::LlmPlanStatus::Refused && last.value().outcome);
    for (const auto& r : last.value().outcome->reasons) {
        const std::string all = r.code + r.where + r.message + r.hint;
        NL_CHECK(!holds(all, list[1]) && !holds(all, list[2]));
    }

    std::printf("name_list_check: OK\n");
    return 0;
}
