// MG-4760: a command reports a file as written only when all of it is on the disk. Each of the five writers runs in this
// process with one write that fails: it ends with its error, names the file, leaves no cut-off file and keeps an older one.
// The same run without the failure then works. The failure is injected in the shared writer; no disk is filled.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_picks.h"
#include "midigenesis/orchestration/factory_record.h"
#include "mg_temp_dir.h"
#include "studio_core.h"

int runSeamPreviewCommand(int argc, char** argv);
int runFactoryPostCommand(int argc, char** argv);

using namespace mg;
namespace fs = std::filesystem;
namespace st = mg::studio;

namespace {

#define CHECK(x) do { if (!(x)) { std::printf("checked_writes_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

void put(const fs::path& p, const std::string& text) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    std::ofstream(p, std::ios::binary) << text;
}

std::string bytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// No temporary file of the writer is left anywhere below `d`.
bool noLeftovers(const fs::path& d) {
    for (const auto& e : fs::recursive_directory_iterator(d))
        if (e.path().extension() == ".tmp") return false;
    return true;
}

// The next saves of a file with this name fail while the object lives.
struct FailingWrite {
    explicit FailingWrite(const char* name, platform::SaveStep step = platform::SaveStep::Flush) { platform::setSaveFaultForTest(step, name); }
    ~FailingWrite() { platform::setSaveFaultForTest(platform::SaveStep::None); }
    FailingWrite(const FailingWrite&) = delete;
    FailingWrite& operator=(const FailingWrite&) = delete;
};

struct Ran {
    int code = -1;
    std::string text;  // what the person reads: output and errors
    bool says(const std::string& s) const {
        if (text.find(s) != std::string::npos) return true;
        std::printf("checked_writes_check: '%s' is not in: %s\n", s.c_str(), text.c_str());
        return false;
    }
};

// The file got its name, but the disk did not confirm the folder: that counts as written, and the person reads a remark.
const char* const kNotConfirmed = "the folder could not be flushed";

Ran command(int (*run)(int, char**), std::vector<std::string> args) {
    std::vector<char*> argv;
    for (auto& a : args) argv.push_back(a.data());
    argv.push_back(nullptr);
    std::ostringstream out;
    std::streambuf* const oldOut = std::cout.rdbuf(out.rdbuf());
    std::streambuf* const oldErr = std::cerr.rdbuf(out.rdbuf());
    Ran r;
    r.code = run(static_cast<int>(args.size()), argv.data());
    std::cout.rdbuf(oldOut);
    std::cerr.rdbuf(oldErr);
    r.text = out.str();
    return r;
}

Ran studio(std::vector<std::string> args) {
    args.insert(args.begin(), "studio");
    st::Host h;
    h.program = "checked_writes_check";
    std::ostringstream out, err;
    std::istringstream in;
    Ran r;
    r.code = st::run(args, h, out, err, in, st::builtinRegistry());
    r.text = out.str() + err.str();
    return r;
}

int seamPreview(const fs::path& d) {
    Composition c;
    c.title = "seam";
    Section verse, chorus;
    verse.label = "verse";
    verse.bars = 4;
    chorus.label = "chorus";
    chorus.startBar = 4;
    chorus.bars = 2;
    c.sections = {verse, chorus};
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 24; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i % 5;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    fs::create_directories(d);
    CHECK(saveProject((d / "seam.mgproj").string(), c).ok());
    for (const char* name : {"tension.mid", "seam-preview.json"}) {
        const fs::path out = d / (std::string("fail-") + name);
        const FailingWrite failing(name);
        const Ran r = command(runSeamPreviewCommand, {"midigenesis", "seam-preview", "--seam", "1", "--out", out.string(), (d / "seam.mgproj").string()});
        CHECK(r.code == 3);
        CHECK(r.says(std::string("cannot write ") + name));
        CHECK(!fs::exists(out / name));
        CHECK(noLeftovers(out));
    }
    {
        const FailingWrite unconfirmed("tension.mid", platform::SaveStep::FolderFlush);
        const Ran r = command(runSeamPreviewCommand, {"midigenesis", "seam-preview", "--seam", "1", "--out", (d / "noted").string(), (d / "seam.mgproj").string()});
        CHECK(r.code == 0);
        CHECK(r.says(kNotConfirmed));
        CHECK(fs::exists(d / "noted" / "tension.mid") && fs::exists(d / "noted" / "seam-preview.json"));
    }
    const Ran r = command(runSeamPreviewCommand, {"midigenesis", "seam-preview", "--seam", "1", "--out", (d / "good").string(), (d / "seam.mgproj").string()});
    if (r.code != 0) std::printf("checked_writes_check: seam-preview: %s\n", r.text.c_str());
    CHECK(r.code == 0);
    CHECK(fs::exists(d / "good" / "seam-preview.json"));
    return 0;
}

int metricCards(const fs::path& d) {
    const std::vector<std::string> args = {"metrics", "card", "--all", "--markdown", d.string(), "--overwrite", "--json"};
    fs::create_directories(d);
    CHECK(studio(args).code == 0);
    std::string page;
    for (const auto& e : fs::recursive_directory_iterator(d))
        if (e.path().extension() == ".md" && (page.empty() || e.path().filename().string() < page)) page = e.path().filename().string();
    CHECK(!page.empty());
    const std::string older = "an older page\n", good = bytes(d / page);
    put(d / page, older);
    {
        const FailingWrite failing(page.c_str());
        const Ran r = studio(args);
        CHECK(r.code == 3);
        CHECK(r.says("studio.io.output"));
        CHECK(r.says("cannot write the page " + page));
        CHECK(bytes(d / page) == older);
        CHECK(noLeftovers(d));
    }
    {
        const FailingWrite unconfirmed(page.c_str(), platform::SaveStep::FolderFlush);
        const Ran r = studio(args);
        CHECK(r.code == 0);
        CHECK(r.says(kNotConfirmed));
        CHECK(bytes(d / page) == good);
    }
    CHECK(studio(args).code == 0);
    CHECK(bytes(d / page) == good);
    return 0;
}

int provenance(const fs::path& d) {
    put(d / "inventory.tsv", "One\t\t\t\t\t\n");
    const fs::path out = d / "record.json";
    const std::vector<std::string> args = {"midigenesis", "factory", "provenance", "historical", "--inventory", (d / "inventory.tsv").string(), "--out", out.string()};
    {
        const FailingWrite failing("record.json");
        const Ran r = command(runFactoryPostCommand, args);
        CHECK(r.code == 3);
        CHECK(r.says("[provenance.io] cannot write " + out.string()));
        CHECK(!fs::exists(out));
        CHECK(noLeftovers(d));
    }
    const Ran made = command(runFactoryPostCommand, args);
    if (made.code != 0) std::printf("checked_writes_check: provenance: %s\n", made.text.c_str());
    CHECK(made.code == 0);
    const std::string record = bytes(out);
    CHECK(!record.empty() && record.back() == '\n');
    const Ran again = command(runFactoryPostCommand, args);
    CHECK(again.code == 2);
    CHECK(again.says("exists; records are never replaced"));
    CHECK(bytes(out) == record);

    // `step` writes through the same place.
    put(d / "before.mgchart", "before\n");
    put(d / "after.mgchart", "after\n");
    Json parent = JsonObject{{"schema", "mg.provenance.forward/1"}, {"title", "One"}, {"credited", JsonObject{{"chart_sha256", sha256Hex("before\n")}}}};
    parent["sha256"] = sha256Hex(parent.dump());
    put(d / "parent.json", parent.dump());
    const fs::path next = d / "step.json";
    const std::vector<std::string> step = {"midigenesis", "factory", "provenance", "step", "--parent-record", (d / "parent.json").string(), "--operation", "edit",
                                           "--before-chart", (d / "before.mgchart").string(), "--after-chart", (d / "after.mgchart").string(), "--out", next.string()};
    {
        const FailingWrite failing("step.json");
        const Ran r = command(runFactoryPostCommand, step);
        CHECK(r.code == 3);
        CHECK(r.says("[provenance.io] cannot write " + next.string()));
        CHECK(!fs::exists(next));
    }
    const Ran stepped = command(runFactoryPostCommand, step);
    if (stepped.code != 0) std::printf("checked_writes_check: provenance step: %s\n", stepped.text.c_str());
    CHECK(stepped.code == 0);
    CHECK(fs::exists(next));
    return 0;
}

// One delivered song with a MIDI file, as tests/core/test_factory_picks.cpp makes it.
bool song(const fs::path& run) {
    using namespace mg::factory;
    const std::string hash(64, 'a');
    const fs::path d = run / "song-0001";
    const Json header = JsonObject{
        {"schema", kSongSchema}, {"run_id", "run-test"}, {"cell", 1}, {"purpose", "dev"}, {"mock", false},
        {"build", JsonObject{{"version", "0.0.0-test"}, {"commit", "0000000"}}}, {"brief", JsonObject{{"sha256", hash}, {"seed", "7"}, {"title", "Groove"}}},
        {"prompt", JsonObject{{"schema", "mg.factory.prompt/1"}, {"sha256", hash}}},
        {"arm", JsonObject{{"label", "cli x funk-chart3@1"}, {"route", "cli"}, {"model", "test-model"}, {"effort", "default"}, {"tools", "none"}}},
        {"cli", JsonObject{{"version", "0.0.0"}, {"flags", JsonArray{}}, {"argv_sha256", hash}, {"auth_mode", "subscription"}}},
        {"consent", "consent-test-1"}, {"created", JsonObject{{"utc", "2026-12-17T20:00:00Z"}, {"est", "2026-12-17T15:00:00-05:00"}}}};
    if (!writeHeader(d.string(), header)) return false;
    const auto add = [&](const char* kind, Json data, std::vector<std::string> names = {}) {
        EventInput e;
        e.kind = kind;
        e.authorKind = "tool";
        e.author = "test";
        e.authorVersion = "1";
        e.reason = "test";
        e.utc = "2026-12-17T20:01:00Z";
        e.files = std::move(names);
        e.data = std::move(data);
        const auto r = appendEvent(d.string(), e);
        if (!r) std::printf("checked_writes_check: %s: %s\n", kind, r.error().message.c_str());
        return r.ok();
    };
    const std::string reply = "BEGIN CHART\nEND CHART\n";
    put(d / "reply.txt", reply);
    put(d / "song.mid", "MThd planted");
    return add("send", JsonObject{{"attempt", "first"}, {"user_sha256", hash}, {"system_sha256", hash}}) &&
           add("result", JsonObject{{"outcome", "ok"}, {"reply_sha256", sha256Hex(reply)}}, {"reply.txt"}) &&
           add("step", JsonObject{{"name", "midi"}, {"input_sha256", hash}, {"output_sha256", hash}}, {"song.mid"}) &&
           add("step", JsonObject{{"name", "scores"}, {"input_sha256", hash}, {"output_sha256", hash},
                                  {"facts", JsonObject{{"bpm", 90}, {"metre", "4/4"}, {"scale", "A minor"}, {"feel", "straight"}}}}) &&
           add("state", JsonObject{{"value", "delivered"}, {"reasons", JsonArray{}}});
}

int picks(const fs::path& root) {
    int n = 0;
    for (const char* name : {"READ ME.txt", "0 Play first.m3u8", "picks.json", ""}) {
        const fs::path run = root / ("run-" + std::to_string(++n));
        CHECK(song(run));
        const FailingWrite failing(name);
        const auto r = factory::pickPlayFirst(run.string(), 1);
        if (std::string(name).empty()) {
            if (!r) std::printf("checked_writes_check: picks: %s %s\n", r.error().code.c_str(), r.error().message.c_str());
            CHECK(r.ok());
            CHECK(bytes(run / factory::kPlayFirstDir / "picks.json") == r.value().dump() + "\n");
            continue;
        }
        CHECK(!r);
        CHECK(r.error().code == "io.write");
        CHECK(r.error().message.find(std::string("cannot write the pick file ") + name) != std::string::npos);
        CHECK(!fs::exists(run / factory::kPlayFirstDir / name));
        CHECK(noLeftovers(run));
    }
    const fs::path run = root / "run-noted";
    CHECK(song(run));
    const FailingWrite unconfirmed("picks.json", platform::SaveStep::FolderFlush);
    std::string note;
    CHECK(factory::pickPlayFirst(run.string(), 1, &note).ok());
    CHECK(note.find(kNotConfirmed) != std::string::npos);
    CHECK(fs::exists(run / factory::kPlayFirstDir / "picks.json"));
    return 0;
}

// The first file of the set by name; theoryFixtures checks it. So each part below needs no run of the others.
const fs::path kFirstFixture = "cd.dc-chorale-k03min-0199.label.json";

std::vector<std::string> fixtureArgs(const fs::path& out) { return {"theory", "fixtures", "generate", "--split", "dev", "--out", out.string(), "--json"}; }

int theoryFixtures(const fs::path& d) {
    const auto args = [&](const char* out) { return fixtureArgs(d / out); };
    fs::create_directories(d / "good");
    fs::create_directories(d / "fail");
    const Ran good = studio(args("good"));
    if (good.code != 0) std::printf("checked_writes_check: fixtures: %s\n", good.text.c_str());
    CHECK(good.code == 0);
    fs::path name;
    for (const auto& e : fs::recursive_directory_iterator(d / "good"))
        if (e.is_regular_file() && (name.empty() || e.path().filename() < name)) name = e.path().filename();
    CHECK(name == kFirstFixture);
    {  // a file that another program makes under a fixture's name while the set is written stays
        fs::create_directories(d / "meanwhile");
        const fs::path theirs = d / "meanwhile" / "dev" / name;
        platform::setBeforeSaveForTest(name, [&] { put(theirs, "theirs"); });
        const Ran r = studio(args("meanwhile"));
        platform::setBeforeSaveForTest("", {});
        CHECK(r.code == 7);
        CHECK(r.says(name.string() + " under --out already exists and was not changed"));
        CHECK(bytes(theirs) == "theirs");
        CHECK(noLeftovers(d / "meanwhile"));
    }
    const FailingWrite failing(name.string().c_str());
    const Ran r = studio(args("fail"));
    CHECK(r.code == 3);
    CHECK(r.says("studio.io.output"));
    CHECK(r.says(name.string() + " could not be written"));
    for (const auto& e : fs::recursive_directory_iterator(d)) CHECK(e.path().filename() != name || e.path().string().find("fail") == std::string::npos);
    CHECK(noLeftovers(d));
    return 0;
}

// The set is written, but the disk doesn't confirm the folder of one file: it counts as written, with a remark.
int theoryFixturesNoted(const fs::path& d) {
    const FailingWrite unconfirmed(kFirstFixture.string().c_str(), platform::SaveStep::FolderFlush);
    fs::create_directories(d / "noted");
    const Ran r = studio(fixtureArgs(d / "noted"));
    CHECK(r.code == 0);
    CHECK(r.says(kNotConfirmed));
    CHECK(fs::exists(d / "noted" / "dev" / kFirstFixture));
    CHECK(noLeftovers(d));
    return 0;
}

int theoryManifest(const fs::path& d, const fs::path& repo) {
    const std::vector<std::string> manifest = {"theory", "fixtures", "write-manifest", "--root", repo.string(), "--definitions",
                                               (repo / "docs/lab/engineering/rounds/round6/contracts/theory-definitions.md").string(), "--out", (d / "manifest").string(), "--json"};
    fs::create_directories(d / "manifest");
    {
        const FailingWrite failing("manifest.json");
        const Ran r = studio(manifest);
        CHECK(r.code == 3);
        CHECK(r.says("manifest.json could not be written"));
        CHECK(!fs::exists(d / "manifest" / "manifest.json"));
        CHECK(noLeftovers(d / "manifest"));
    }
    return 0;
}

// `studio audibility plan`: a mix that changes between its hash and its copy stops the plan, and no plan is written. A job
// file whose folder the disk did not confirm counts as written, with a remark.
int audibilityPlan(const fs::path& d) {
    put(d / "template.RPP", "<REAPER_PROJECT 0.1 \"7.22/win64\"\n>\n");
    put(d / "kit" / "levels.tsv", "15\t0.0\n");
    const std::string mix = "15\t-1.5\n";
    put(d / "mix" / "006" / "gain.tsv", mix);
    const std::string lowcut = "15\t80\n";
    put(d / "mix" / "006" / "lowcut.tsv", lowcut);
    const std::string tpl = sha256Hex(bytes(d / "template.RPP"));
    const Json cell = JsonObject{
        {"schema", "mg.audibility.cell/1"},
        {"template", JsonObject{{"rpp_sha256", tpl}, {"fx_state_sha256", sha256Hex("levels.tsv\t" + sha256Hex("15\t0.0\n") + "\n")}, {"reaper_version", "7.22/win64"}}},
        {"title", "006"}, {"mix_sha256", sha256Hex("gain.tsv\t" + sha256Hex(mix) + "\nlowcut.tsv\t" + sha256Hex(lowcut) + "\n")}, {"track", "15 Organ"}, {"key", 47}, {"trigger", 47},
        {"velocity", 20}, {"gate_s", 1}, {"cc", JsonObject{{"cc7", Json()}, {"cc11", 0}, {"bend", Json()}, {"cc11_curve", JsonArray{}}, {"cc11_plateau_s", Json()}}},
        {"keyswitch", Json()}};
    const std::string cells = Json(JsonObject{{"schema", "mg.audibility.cells/1"}, {"cells", JsonArray{cell}}}).dump();
    put(d / "cells.json", cells);
    const std::string permit = Json(JsonObject{{"schema", "mg.audibility.permit/1"}, {"offline", true}, {"expires_utc", "2026-12-16T21:00:00Z"},
                                               {"cells_sha256", sha256Hex(cells)}, {"cell_count", 1}, {"template_sha256", tpl}}).dump();
    put(d / "permit.json", permit);
    CHECK(platform::setEnv("MG_AUDIBILITY_PERMIT", sha256Hex(permit)));
    const auto plan = [&](const char* root) {
        fs::create_directories(d / root);
        return studio({"audibility", "plan", (d / "cells.json").string(), "--template", (d / "template.RPP").string(), "--kit", (d / "kit").string(), "--mix",
                       (d / "mix").string(), "--permit", (d / "permit.json").string(), "--root", (d / root).string(), "--clock", "2026-12-16T20:00:00Z", "--json"});
    };
    platform::setBeforeSaveForTest("cell.json", [&] { put(d / "mix" / "006" / "gain.tsv", "15\t-9.0\n"); });
    const Ran changed = plan("changed");
    platform::setBeforeSaveForTest("", {});
    CHECK(changed.code == 3);
    CHECK(changed.says("studio.io.audibility"));
    CHECK(changed.says("the mix of title 006 changed while the plan was made; run the plan again"));
    CHECK(!fs::exists(d / "changed" / "jobs.tsv") && !fs::exists(d / "changed" / "plan.json"));
    put(d / "mix" / "006" / "gain.tsv", mix);
    CHECK(plan("changed").code == 0);  // the plan can be run again, as the message says
    std::string jobId;
    for (const auto& e : fs::directory_iterator(d / "changed" / "jobs")) jobId = e.path().filename().string();
    {  // a file that another program makes under the name of a mix file in that instant stays
        const fs::path theirs = d / "instant" / "jobs" / jobId / "gain.tsv";
        platform::setBeforeSaveForTest("gain.tsv", [&] { put(theirs, "theirs"); });
        const Ran r = plan("instant");
        platform::setBeforeSaveForTest("", {});
        CHECK(r.code == 7);
        CHECK(r.says("has the name of a job file") && bytes(theirs) == "theirs");
        CHECK(!fs::exists(d / "instant" / "jobs.tsv"));
    }
    {  // no copy of a mix that changed is ever made, so a plan that ended early leaves none that the next plan would call another program's
        const FailingWrite failing("lowcut.tsv");
        platform::setBeforeSaveForTest("cell.json", [&] { put(d / "mix" / "006" / "gain.tsv", "15\t-9.0\n"); });
        const Ran r = plan("early");
        platform::setBeforeSaveForTest("", {});
        put(d / "mix" / "006" / "gain.tsv", mix);
        CHECK(r.code == 3);
        CHECK(!fs::exists(d / "early" / "jobs" / jobId / "gain.tsv"));
    }
    CHECK(plan("early").code == 0);
    {
        const FailingWrite failing("gain.tsv");
        const Ran r = plan("copy");
        CHECK(r.code == 3);
        CHECK(r.says("cannot copy the mix file gain.tsv of title 006 into the job folder"));
        CHECK(!fs::exists(d / "copy" / "jobs.tsv"));
    }
    const FailingWrite unconfirmed("jobs.tsv", platform::SaveStep::FolderFlush);
    const Ran noted = plan("noted");
    if (noted.code != 0) std::printf("checked_writes_check: audibility: %s\n", noted.text.c_str());
    CHECK(noted.code == 0);
    CHECK(noted.says(kNotConfirmed));
    CHECK(fs::exists(d / "noted" / "jobs.tsv"));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(checked_writes_check, int argc, char** argv) {
    // <repository> <part>: five tests run the parts side by side, because one test took up to 294 s of its 300 s on the CI machines.
    if (argc != 3) return 2;
    const std::string part = argv[2];
    if (part != "commands" && part != "fixtures" && part != "fixtures-noted" && part != "manifest" && part != "audibility") return 2;
    const mgtest::ScopedTempDir tmp("mg4760_");
    CHECK(tmp.ok());
    int failed = 0;  // every writer of the part runs, so that a plant shows all the cases it turns red
    if (part == "commands") {
        failed += seamPreview(tmp.path() / "seam");
        failed += metricCards(tmp.path() / "cards");
        failed += provenance(tmp.path() / "provenance");
        failed += picks(tmp.path() / "picks");
    }
    if (part == "fixtures") failed += theoryFixtures(tmp.path() / "theory");
    if (part == "fixtures-noted") failed += theoryFixturesNoted(tmp.path() / "theory");
    if (part == "manifest") failed += theoryManifest(tmp.path() / "theory", argv[1]);
    if (part == "audibility") failed += audibilityPlan(tmp.path() / "audibility");
    if (failed == 0) std::printf("checked_writes_check: OK\n");
    return failed == 0 ? 0 : 1;
}
