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
    explicit FailingWrite(const char* name) { platform::setSaveFaultForTest(platform::SaveStep::Flush, name); }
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

Ran studio(const std::vector<std::string>& args) {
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
    return 0;
}

int theoryFixtures(const fs::path& d) {
    const auto args = [&](const char* out) { return std::vector<std::string>{"theory", "fixtures", "generate", "--split", "dev", "--out", (d / out).string(), "--json"}; };
    fs::create_directories(d);
    const Ran good = studio(args("good"));
    if (good.code != 0) std::printf("checked_writes_check: fixtures: %s\n", good.text.c_str());
    CHECK(good.code == 0);
    fs::path name;
    for (const auto& e : fs::recursive_directory_iterator(d / "good"))
        if (e.is_regular_file() && (name.empty() || e.path().filename() < name)) name = e.path().filename();
    CHECK(!name.empty());
    const FailingWrite failing(name.string().c_str());
    const Ran r = studio(args("fail"));
    CHECK(r.code == 3);
    CHECK(r.says("studio.io.output"));
    CHECK(r.says(name.string() + " could not be written"));
    for (const auto& e : fs::recursive_directory_iterator(d)) CHECK(e.path().filename() != name || e.path().string().find("fail") == std::string::npos);
    CHECK(noLeftovers(d));
    return 0;
}

}  // namespace

MG_TEST_MAIN(checked_writes_check) {
    const mgtest::ScopedTempDir tmp("mg4760_");
    CHECK(tmp.ok());
    int failed = 0;  // every writer runs, so that a plant shows all the cases it turns red
    failed += seamPreview(tmp.path() / "seam");
    failed += metricCards(tmp.path() / "cards");
    failed += provenance(tmp.path() / "provenance");
    failed += picks(tmp.path() / "picks");
    failed += theoryFixtures(tmp.path() / "theory");
    if (failed == 0) std::printf("checked_writes_check: OK\n");
    return failed == 0 ? 0 : 1;
}
