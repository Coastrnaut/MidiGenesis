// MG-4834: backlog.mg_4834.failed_output. A song that was made is named when one of its files can't be written, and the files
// can be written from it later; a place that can't be written is refused before a draft is stored or a provider is asked; of
// several files the ones written, replaced and not written are named.
// Planted faults: only the file's error comes back; no check before the draft; the files already written are not named.
// In-memory songs; Qt-free, offline. Usage: studio_song_failed_output_check <work dir> <song.mgl>. Prints "studio_song_failed_output_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

using mg::Json;
using namespace mg::ws;
namespace st = mg::studio;
namespace fs = std::filesystem;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

fs::path g_work;
std::map<std::string, std::shared_ptr<MemoryWorkspaceStore>> g_stores;

std::string writeFile(const std::string& name, const std::string& text) {
    const fs::path p = g_work / name;
    std::ofstream out(p, std::ios::binary);
    out << text;
    return mg::pathToUtf8(p);
}

std::shared_ptr<MemoryWorkspaceStore> buildFresh() {
    auto store = std::make_shared<MemoryWorkspaceStore>();
    auto ms = std::make_shared<std::int64_t>(1764892800000);
    auto state = std::make_shared<std::uint64_t>(0x4834);
    IdGenerator ids([ms] { return *ms += 7; },
                    [state](std::uint8_t* out, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            *state = *state * 6364136223846793005ull + 1442695040888963407ull;
                            out[i] = static_cast<std::uint8_t>(*state >> 56);
                        }
                        return true;
                    });
    WorkspaceService::Clock clock = [ms] { return UtcTime{*ms += 11}; };
    auto svc = WorkspaceService::create(*store, "Failed output", ids, clock);
    if (!svc.ok()) return {};
    return store;
}

st::Host testHost() {
    st::Host h;
    h.program = "studio_song_failed_output_check";
    h.openProject = [](const std::string& dir, bool, bool dryRun) -> mg::Result<st::ProjectAccess> {
        auto k = g_stores.find(dir);
        if (k == g_stores.end()) return mg::Error{"ws.cli.not_found", "no such test project"};
        st::ProjectAccess a;
        a.store = dryRun ? buildFresh() : k->second;
        return a;
    };
    return h;
}

struct RunOut {
    int code = -1;
    Json env;
    const Json& result() const { return env["result"]; }
    std::string errCode() const { return env["error"]["code"].asString(); }
    std::string errMessage() const { return env["error"]["message"].asString(); }
    std::string describe() const { return "exit " + std::to_string(code) + " " + errCode() + " " + errMessage(); }
};

RunOut run(std::vector<std::string> args) {
    args.insert(args.begin(), "studio");
    args.push_back("--json");
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, testHost(), out, err, in);
    auto j = Json::parse(out.str());
    if (j.ok()) r.env = j.value();
    return r;
}

std::string briefFile() {
    Json b = Json::object();
    b["schema"] = "mg.composer.brief/1";
    b["prompt"] = "A bright offline sketch for keys and bass in C major.";
    b["tempo"] = 104;
    return writeFile("brief.json", b.dump());
}

constexpr const char* kSeed = "20261219";

// `name`: a project, or the path of a song file for a run without one.
std::vector<std::string> create(const std::string& name, std::vector<std::string> extra) {
    std::vector<std::string> a = {"song", "create", g_stores.count(name) ? "--project" : "--input", name, "--brief", briefFile(), "--seed", kSeed,
                                  "--clock", "2026-12-19T00:00:00Z"};
    for (auto& e : extra) a.push_back(e);
    return a;
}

std::size_t songBranches(const std::string& name) {
    auto svc = WorkspaceService::open(*g_stores[name]);
    std::size_t n = 0;
    if (!svc.ok()) return n;
    auto bs = svc->branches();
    if (bs.ok())
        for (const auto& b : bs.value()) n += b.name.rfind("song-", 0) == 0;
    return n;
}

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
std::string at(const std::string& name) { return mg::pathToUtf8(g_work / name); }
std::string draftOf(const std::string& name) {
    auto svc = WorkspaceService::open(*g_stores[name]);
    if (!svc.ok()) return "";
    auto bs = svc->branches();
    if (bs.ok())
        for (const auto& b : bs.value())
            if (b.name.rfind("song-", 0) == 0) return b.name;
    return "";
}

// Another program makes the second file while the song is being made.
struct FileAppears {
    explicit FileAppears(std::string path) {
        st::setOutputProbeForTest([p = std::move(path)](const std::vector<st::OutputItem>&) { std::ofstream(mg::pathFromUtf8(p), std::ios::binary) << "theirs"; });
    }
    ~FileAppears() { st::setOutputProbeForTest({}); }
};

void madeSongIsNamed() {
    for (const bool approve : {false, true}) {
        const std::string name = approve ? "approve" : "generate";
        g_stores[name] = buildFresh();
        const std::string midi = at(name + ".mid"), plan = at(name + ".mgl");
        std::vector<std::string> extra = {"--until", name, "--out", midi, "--plan-out", plan};
        if (approve) extra.push_back("--approve");
        const auto r = [&] {
            const FileAppears other(plan);
            return run(create(name, extra));
        }();
        const std::string draft = draftOf(name), text = r.errMessage();
        EXPECT(r.code == 7 && r.errCode() == "studio.output.exists", name + ": the code stays: " + r.describe());
        EXPECT(!draft.empty() && has(text, "the song was made and is on draft " + draft + " (version rev_"), name + ": draft and version: " + text);
        EXPECT(has(text, "already written: " + midi + "; not written: " + plan), name + ": the files: " + text);
        EXPECT(has(text, "--resume") && has(text, "--overwrite"), name + ": what to do: " + text);
        EXPECT(has(text, "the approval was not recorded") == approve, name + ": the approval: " + text);
        EXPECT(!has(text, "song was not changed"), name + ": no false sentence: " + text);
        EXPECT(r.result()["draft"].asString() == draft && !r.result()["revision"]["id"].asString().empty(), name + ": the error result: " + r.env.dump());

        std::vector<std::string> again = {"--until", name, "--out", midi, "--plan-out", plan, "--overwrite", "--resume"};
        if (approve) again.push_back("--approve");
        const auto w = run(create(name, again));
        EXPECT(w.code == 0 && fs::file_size(mg::pathFromUtf8(plan)) > 6, name + ": the files are written later: " + w.describe());
        EXPECT(w.result()["revision"]["id"].asString() == r.result()["revision"]["id"].asString(), name + ": from the stored song");
    }
}

// The song and its files are there, and only the approval can't be stored.
void lostApprovalIsNamed() {
    for (const bool files : {false, true}) {
        const std::string name = files ? "lost with files" : "lost", midi = at(name + ".mid");
        g_stores[name] = buildFresh();
        std::vector<std::string> make = {"--until", "generate"};
        if (files) make.insert(make.end(), {"--out", midi});
        const auto made = run(create(name, make));
        EXPECT(made.code == 0, name + ": the song: " + made.describe());
        std::vector<std::string> approve = {"--until", "approve", "--approve", "--resume"};
        if (files) approve.insert(approve.end(), {"--out", midi, "--overwrite"});
        g_stores[name]->failNextCommitForTest();
        const auto r = run(create(name, approve));
        const std::string draft = draftOf(name), text = r.errMessage();
        EXPECT(r.code != 0 && has(text, "; the song was made and is on draft " + draft + " (version rev_"), name + ": draft and version: " + r.describe());
        EXPECT(has(text, "only the approval was not recorded") && has(text, "--resume") && has(text, "no provider is asked again"), name + ": what to do: " + text);
        EXPECT(has(text, "its files were written") == files && has(text, "--overwrite") == files, name + ": the files: " + text);
        EXPECT(r.result()["draft"].asString() == draft && r.result()["revision"]["id"].asString() == made.result()["revision"]["id"].asString(), name + ": the error result: " + r.env.dump());
        const auto w = run(create(name, approve));
        EXPECT(w.code == 0 && w.result()["revision"]["id"].asString() == made.result()["revision"]["id"].asString(), name + ": the same command approves it: " + w.describe());
    }
}

// The draft's record holds a choice for a field that this program doesn't know; the plan is stored already.
void refusedPlanValueNamesTheDraft() {
    g_stores["value"] = buildFresh();
    const auto planned = run(create("value", {"--until", "plan"}));
    const std::string draft = draftOf("value");
    EXPECT(planned.code == 0 && !draft.empty(), "a stored plan: " + planned.describe());
    auto svc = WorkspaceService::open(*g_stores["value"]);
    if (!svc.ok()) return;
    auto drafts = latestDrafts(svc.value(), draft);
    const auto text = drafts.ok() ? drafts->get("studio.song") : std::nullopt;
    auto rec = Json::parse(text ? *text : std::string());
    EXPECT(rec.ok(), "the draft's record");
    if (!rec.ok()) return;
    rec.value()["accept_plan_value"] = Json(mg::JsonArray{Json("mood")});
    EXPECT(saveDraft(svc.value(), draft, "studio.song", rec.value().dump()).ok(), "the record with the unknown field");
    const auto r = run(create("value", {"--until", "generate", "--resume"}));
    EXPECT(r.code == 2 && r.errCode() == "studio.usage.accept_plan_value", "the choice is refused: " + r.describe());
    EXPECT(has(r.errMessage(), "; the plan stays on draft " + draft + " and no song was made") && !has(r.errMessage(), "nothing was changed"), "what stays: " + r.errMessage());
}

void copyIsNotNamedAsKept(const std::string& song) {
    const std::string plan = at("copy.mgl");
    const FileAppears other(plan);
    const auto r = run(create(song, {"--until", "generate", "--out", at("copy.mid"), "--plan-out", plan}));
    EXPECT(r.code == 7 && has(r.errMessage(), "the song was made on a copy and was not kept"), "a copy: " + r.describe());
    EXPECT(!has(r.errMessage(), "on draft") && !has(r.errMessage(), "--resume"), "a copy names no draft: " + r.errMessage());
}

void placeIsRefusedFirst() {
    const std::string there = writeFile("there.mid", "older");
    const std::string script = writeFile("unused.mock.json", R"({"format": "mg.mock_script", "version": 1, "name": "unused", "replies":
        {"format": "mg.authored_replies", "version": 1, "replies": [{"text": "unused"}]}})");
    struct Case { std::string what, option, path, code; int exit; };
    const std::vector<Case> cases = {{"an existing file", "--out", there, "studio.output.exists", 7},
                                     {"an existing plan file", "--plan-out", there, "studio.output.exists", 7},
                                     {"a missing folder", "--out", at("missing/song.mid"), "studio.io.output", 3}};
    int i = 0;
    for (const auto& c : cases)
        for (const std::string& provider : {std::string("offline"), "mock:" + script}) {
            const std::string name = "place" + std::to_string(i++);
            g_stores[name] = buildFresh();
            const auto r = run(create(name, {"--until", "generate", "--provider", provider, c.option, c.path}));
            EXPECT(r.code == c.exit && r.errCode() == c.code, c.what + " (" + provider + "): " + r.describe());
            EXPECT(songBranches(name) == 0, c.what + " (" + provider + "): no draft, so nothing was asked either");
        }
    // One name for both files: the second would replace the first. [planted: no comparison -> the song is made]
    // MG-4870: the check of every studio command comes first and names it studio.usage.output_is_input.
    g_stores["same"] = buildFresh();
    const auto same = run(create("same", {"--until", "generate", "--out", at("same.mid"), "--plan-out", mg::pathToUtf8(g_work / "." / "same.mid"), "--overwrite"}));
    EXPECT(same.code == 2 && (same.errCode() == "studio.usage.same_output" || same.errCode() == "studio.usage.output_is_input") &&
               songBranches("same") == 0 && !fs::exists(g_work / "same.mid"),
           "one name for both files: " + same.describe());
    g_stores["early"] = buildFresh();
    const auto early = run(create("early", {"--until", "plan", "--out", there}));
    EXPECT(early.code == 0, "a run that ends before the song is made ignores the place: " + early.describe());
}

void severalFilesAreNamed() {
    auto store = buildFresh();
    auto svc = WorkspaceService::open(*store);
    EXPECT(svc.ok(), "a song to write from");
    if (!svc.ok()) return;
    Json params = Json::object();
    params["overwrite"] = Json(true);
    st::Invocation inv(svc.value(), params);
    const std::string a = writeFile("a.txt", "older"), b = at("b.txt"), c = writeFile("c.txt", "older"), d = at("d.txt");
    st::OutputSave fault;
    fault.failAt = mg::platform::SaveStep::Write;
    const auto r = inv.writeOutputs({{a, "new", "txt"}, {b, "new", "txt"}, {c, "new", "txt", &fault}, {d, "new", "txt"}});
    EXPECT(!r.ok() && r.error().code == "studio.io.output", "the third file fails");
    if (!r.ok()) EXPECT(has(r.error().message, "; already written: " + b + "; already replaced: " + a + "; not written: " + c + ", " + d), r.error().message);
    const auto first = inv.writeOutputs({{c, "new", "txt", &fault}, {d, "new", "txt"}});
    EXPECT(!first.ok() && has(first.error().message, "; no file was written; not written: " + c + ", " + d), "the first file fails");
    EXPECT(!fs::exists(mg::pathFromUtf8(d)), "nothing after the failure is written");
    const auto all = inv.writeOutputs({{c, "new", "txt"}, {d, "new", "txt"}});
    EXPECT(all.ok() && all.value().size() == 2 && all.value()[1]["written"].asBool(), "without a fault both are written");
}

}  // namespace

MG_TEST_MAIN_ARGS(studio_song_failed_output_check, int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: studio_song_failed_output_check WORK_DIR SONG\n");
        return 2;
    }
    g_work = argv[1];
    fs::remove_all(g_work);
    fs::create_directories(g_work);
    madeSongIsNamed();
    lostApprovalIsNamed();
    refusedPlanValueNamesTheDraft();
    copyIsNotNamedAsKept(argv[2]);
    placeIsRefusedFirst();
    severalFilesAreNamed();
    if (g_failures == 0) std::printf("studio_song_failed_output_check: OK\n");
    return g_failures == 0 ? 0 : 1;
}
