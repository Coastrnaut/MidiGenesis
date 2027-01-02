// MG-4338, routes 8 and 9: the studio's command line. The command runs in process over a song in memory; the local model is a stand-in
// that keeps what it gets, the other provider is a scripted mock. A song with a private mark (parts, whole, unreadable) sends nothing,
// saves nothing and asks for no consent; the same command on the unmarked song reaches the stand-in.
// form_review (MG-4340, MG-2376): the changed plan of a marked song carries the private line.
// Cases: r8_critique r9_plan_file form_review; all take a folder for their files.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#ifndef _WIN32
#include <sys/wait.h>
#endif

#include "../../core_standalone/private_canary.h"
#include "../../core_standalone/private_closed_copy.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/utc_time.h"
#include "studio_core.h"

using mg::Composition;
using mg::Json;
namespace fs = std::filesystem;
namespace pc = private_canary;
namespace st = mg::studio;
namespace ws = mg::ws;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define SAYS(x, r) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d): exit %d %s %s\n", #x, __FILE__, __LINE__, (r).code, (r).out.substr(0, 700).c_str(), (r).err.substr(0, 200).c_str()); return 1; } } while (0)

namespace {

struct Run {
    int code = -1;
    std::string out, err;
    Json env;
    std::string error() const { return env["error"]["code"].asString(); }
};

struct Yard {
    std::shared_ptr<ws::MemoryWorkspaceStore> store = std::make_shared<ws::MemoryWorkspaceStore>();
    std::vector<st::LocalModelCall> calls;
    const std::ostringstream* said = nullptr;  // the diagnostics of the running command
    std::vector<std::string> saidBefore;       // what stood there when the stand-in got each request
    st::Host host;
    explicit Yard(const Composition& song) {
        auto made = ws::WorkspaceService::create(*store, "Yard");
        auto& svc = made.value();
        ws::ChangeRequest req{"main", svc.snapshot("main").value().token.str(), ws::envelopeFromScore(song).value(), ws::ChangeKind::ManualEdit, "song", "song", {}};
        auto done = svc.commit(req, ws::Actor::user());
        if (!done.ok()) std::fprintf(stderr, "commit: %s\n", done.error().message.c_str());
        host.program = "private_routes_cli_check";
        host.openProject = [s = store](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
            st::ProjectAccess a;
            a.store = s;
            return a;
        };
        host.localModel = [this](const st::LocalModelCall& c) -> st::LocalModelOutcome {
            calls.push_back(c);
            saidBefore.push_back(said ? said->str() : std::string());
            Json body = Json::object();
            body["commentary"] = "The bass stays low.";
            return {st::LocalModelReply{body.dump(), false}, true, false, "ab"};
        };
    }
    Run run(std::vector<std::string> args) {
        std::ostringstream out, err;
        std::istringstream in;
        args.push_back("--json");
        Run r;
        said = &err;
        r.code = st::run(args, host, out, err, in);
        r.out = out.str();
        r.err = err.str();
        said = nullptr;
        if (auto j = Json::parse(r.out); j.ok()) r.env = j.value();
        return r;
    }
    std::size_t events() {
        auto rd = store->read();
        auto e = rd.value()->events(100000);
        return e.ok() ? e.value().size() : 0;
    }
};

// MG-4303 FR-025: the line that stands before a send, once.
const std::string kOpenLine = "private_parts: No part of this song is marked private.\n";
bool saysOnce(const std::string& text) {
    const auto at = text.find(kOpenLine);
    return at != std::string::npos && text.find("private_parts", at + 1) == std::string::npos;
}

struct State {
    const char* name;
    Composition song;
    const char* code;
    bool closedCopy = false;  // restored, and not yet compared with its original: the song itself has no mark
};
std::vector<State> states() {
    return {{"parts", pc::withParts(), "private.part"}, {"whole", pc::whole(), "private.whole_song"}, {"unreadable", pc::unreadable(), "private.unreadable"},
            {"closed_copy", pc::song(), "private.unreadable", true}};
}

bool write(const fs::path& p, const std::string& text) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f << text;
    return static_cast<bool>(f);
}

int critique(const fs::path& dir) {
    CHECK(mg::platform::setEnv(ws::kConsentStoreEnv, mg::pathToUtf8(dir / "consent.json")));
    const std::vector<std::string> ask = {"studio", "critique", "run", "--provider", "local:qwen", "--project", "p"};
    const auto s5a = [&](const std::string& file) {
        return std::vector<std::string>{"studio", "critique", "s5a", "--song", file, "--out", mg::pathToUtf8(dir / "out")};
    };
    fs::create_directories(dir / "out");
    // A plan that compiles, so that it has facts to critique.
    const std::string plan = "MGL 1\nCOMPOSITION \"Yard\"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION A 4 BARS { TYPE VERSE }\n"
                             "HARMONY main { C | F | G | C }\nTRACK LEAD { ROLE LEAD; REGISTER C4..D6; PROGRAM 0 }\n";
    CHECK(write(dir / "open.mgl", plan) && write(dir / "private.mgl", mg::withPrivateLine(plan)));
    // Before any consent is stored: the marked song is refused for its marks, never asked about consent.
    {
        Yard y(pc::withParts());
        const auto r = y.run(ask);
        SAYS(r.error() == "private.part" && r.code == 7 && y.calls.empty(), r);
        const auto t = y.run(s5a(mg::pathToUtf8(dir / "private.mgl")));
        SAYS(t.error() == "private.whole_song" && t.code == 7 && y.calls.empty(), t);
    }
    ws::ConsentStoreFile store(dir / "consent.json");
    CHECK(store.recordProvider("openai-compatible@127.0.0.1:1234", "http://127.0.0.1:1234", "qwen/qwen3.8-27b", "studio", ws::utcNow(), "recorded", {},
                               ws::kLocalConsentTextVersion).ok());
    {
        Yard y(pc::song());
        const auto r = y.run(ask);
        SAYS(r.code == 0 && y.calls.size() == 1, r);
        const auto t = y.run(s5a(mg::pathToUtf8(dir / "open.mgl")));
        SAYS(y.calls.size() == 2, t);
        SAYS(saysOnce(y.saidBefore[0]) && saysOnce(r.err), r);
        SAYS(saysOnce(y.saidBefore[1]) && saysOnce(t.err), t);
        for (const auto& c : y.calls) CHECK(c.request.turns.front().text.find("private_parts") == std::string::npos);
        auto dry = ask;
        dry.push_back("--dry-run");
        const auto d = y.run(dry);  // nothing is sent, so nothing is said
        SAYS(d.code == 0 && y.calls.size() == 2 && d.err.find("private_parts") == std::string::npos, d);
    }
    for (const auto& s : states()) {
        Yard y(s.song);
        CHECK(!s.closedCopy || pc::closeAsRestoredCopy(*y.store));
        const auto events = y.events();
        const auto r = y.run(ask);
        SAYS(r.error() == s.code && r.code == 7, r);
        SAYS(y.calls.empty() && y.events() == events, r);
        SAYS(pc::foundIn(r.out + r.err).empty(), r);
        const auto t = y.run(s5a(mg::pathToUtf8(dir / "private.mgl")));
        SAYS(t.error() == "private.whole_song" && y.calls.empty(), t);
        // The critic that only measures on this computer stays usable.
        const auto here = y.run({"studio", "critique", "run", "--project", "p", "--dry-run"});
        SAYS(here.code == 0, here);
    }
    return 0;
}

int planFile(const fs::path& dir) {
    const std::string mock = mg::pathToUtf8(dir / "ok.mock.json");
    CHECK(write(dir / "ok.mock.json", R"({"format":"mg.mock_script","version":1,"name":"ok","replies":{"format":"mg.authored_replies","version":1,)"
                                      R"("replies":[{"text":"{\"answer\":\"ok\"}"},{"text":"{\"answer\":\"ok\"}"}]}})"));
    CHECK(write(dir / "brief.json", R"({"schema":"mg.composer.brief/1","prompt":"a calm song in D minor"})"));
    const std::string brief = mg::pathToUtf8(dir / "brief.json");
    const std::vector<std::vector<std::string>> ways = {
        {"studio", "provider", "send", "--project", "p", "--prompt", "hello", "--provider", "mock:" + mock},
        {"studio", "song", "create", "--project", "p", "--brief", brief, "--until", "plan", "--provider", "mock:" + mock},
        {"studio", "role", "run", "bass_specialist", "--task", "tighten the bass", "--project", "p", "--provider", "mock:" + mock},
    };
    {
        Yard y(pc::song());
        auto r = y.run({"studio", "consent", "record", "--project", "p", "--scope", "mock", "--i-agree"});
        SAYS(r.code == 0, r);
        r = y.run({"studio", "budget", "set", "--project", "p", "--session", "studio", "--max-requests", "20"});
        SAYS(r.code == 0, r);
        r = y.run(ways[0]);
        SAYS(r.code == 0 && r.env["result"]["provider_calls"].asInt() == 1 && saysOnce(r.err), r);
        for (std::size_t i = 1; i < ways.size(); ++i) {  // whatever the scripted answer leads to, it isn't a refusal for marks
            r = y.run(ways[i]);
            SAYS(r.error().rfind("private.", 0) != 0 && saysOnce(r.err), r);
        }
        // A text that came from a song with private parts isn't sent from another song either.
        r = y.run({"studio", "provider", "send", "--project", "p", "--prompt", mg::withPrivateLine("MGL 1"), "--provider", "mock:" + mock});
        SAYS(r.error() == "private.whole_song" && r.code == 7, r);
    }
    for (const auto& s : states()) {
        Yard y(s.song);  // no consent, no budget: the marks come first
        CHECK(!s.closedCopy || pc::closeAsRestoredCopy(*y.store));
        const auto events = y.events();
        for (const auto& way : ways) {
            const auto r = y.run(way);
            SAYS(r.error() == s.code && r.code == 7, r);
            SAYS(y.events() == events && pc::foundIn(r.out + r.err).empty(), r);
        }
        const auto here = y.run({"studio", "provider", "send", "--project", "p", "--prompt", "hello"});  // offline: nobody is contacted
        SAYS(here.code == 0 && here.err.find("private_parts") == std::string::npos, here);
    }
    return 0;
}

// MG-4340: `analyze form-review --open-end` gives a plan text of the song. Whoever stores it as a file hands it on, so it says that the song is private.
int formReview() {
    const auto parsed = mg::mgl::parseText("MGL 1\nCOMPOSITION \"Open prechorus\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                                           "SECTION verse 4 BARS { ENERGY 0.5; HARMONY vp }\nSECTION prechorus 4 BARS { ENERGY 0.6; HARMONY vp }\n"
                                           "SECTION chorus 4 BARS { ENERGY 0.8; HARMONY ch }\nHARMONY vp { I | vi | IV | I }\nHARMONY ch { IV | V | vi | I }\n"
                                           "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_octave; ROLE bass; REGISTER E1..E3 }\n");
    CHECK(parsed.ok());
    mg::mgl::CompileOptions options;
    options.seed = 1;
    const auto compiled = mg::mgl::compile(*parsed.document, options);
    CHECK(compiled.ok());
    const mg::mgl::Project project{*parsed.document, *compiled.composition};
    const auto planOf = [](Yard& y) {
        const auto r = y.run({"studio", "analyze", "form-review", "--project", "p", "--open-end", "prechorus"});
        if (r.code != 0) std::fprintf(stderr, "form-review: exit %d %s\n", r.code, r.out.substr(0, 700).c_str());
        return r.code == 0 ? r.env["result"]["open_end"]["plan_mgl"].asString() : std::string();
    };
    std::string open;
    for (const char* state : {"open", "marked", "marked_elsewhere", "closed_copy"}) {
        const std::string is = state;
        mg::mgl::Project p = project;
        if (is == "marked") CHECK(mg::setPrivateMarks(p.score, {pc::trackMark(p.score, 0)}).ok());
        Yard y(p.score);
        auto svc = ws::WorkspaceService::open(*y.store);
        CHECK(svc.ok());
        ws::ChangeRequest req{"main", svc->snapshot("main").value().token.str(), ws::envelopeFromProject(p).value(), ws::ChangeKind::MglCompile, "plan", "song", {}};
        CHECK(svc->commit(req, ws::Actor::user()).ok());
        if (is == "marked_elsewhere") {  // the reviewed branch has no mark of its own
            CHECK(svc->createBranch("Other", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
            auto other = ws::envelopeFromScore(p.score).value();
            CHECK(mg::setPrivateMarks(other.score, {pc::trackMark(p.score, 0)}).ok());
            CHECK(svc->commit({"Other", svc->snapshot("Other").value().token.str(), other, ws::ChangeKind::ManualEdit, "mark", "song", {}}, ws::Actor::user()).ok());
            CHECK(!mg::hasPrivateMarks(svc->snapshot("main")->envelope.score));
        }
        CHECK(is != "closed_copy" || pc::closeAsRestoredCopy(*y.store));
        const std::string plan = planOf(y);
        CHECK(!plan.empty());
        if (is == "open") {
            CHECK(!mg::isPrivateText(plan));
            open = plan;
            continue;
        }
        if (plan != mg::withPrivateLine(open)) std::fprintf(stderr, "%s: the plan has no private line, or is another plan\n", state);
        CHECK(plan == mg::withPrivateLine(open));
    }
    return 0;
}

// MG-4340: the built `midigenesis` program, run as a person runs it (exit code and standard error; standard output is dropped).
struct Exe {
    int code = -1;
    std::string err;
};
std::string quoted(const std::string& s) {
    std::string o = "\"";
    for (char c : s) o += c == '"' ? std::string("\\\"") : std::string(1, c);
    return o + "\"";
}
Exe runExe(const std::string& exe, const std::vector<std::string>& args, const fs::path& errFile) {
    std::string cmd = quoted(exe);
    for (const auto& a : args) cmd += " " + quoted(a);
    cmd += " 2> " + quoted(mg::pathToUtf8(errFile));
    Exe r;
#ifdef _WIN32
    FILE* p = _popen(("\"" + cmd + "\"").c_str(), "rb");
#else
    FILE* p = popen(cmd.c_str(), "r");
#endif
    if (!p) return r;
    char buf[4096];
    while (std::fread(buf, 1, sizeof buf, p) > 0) {}
#ifdef _WIN32
    r.code = _pclose(p);
#else
    const int status = pclose(p);
    r.code = status == -1 ? -1 : WIFEXITED(status) ? WEXITSTATUS(status) : 128;
#endif
    std::ifstream in(errFile, std::ios::binary);
    r.err.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return r;
}

// MG-4340: every file that a command writes from a marked song comes with a warning, and carries the marks where it can.
// `exe` (optional): the built midigenesis program; `midigenesis export SONG.mgproj --out OUT.mid` warns too (src/cli/main.cpp main).
int exported(const fs::path& dir, const std::string& exe) {
    for (const auto& s : states()) {
        Yard y(s.song);
        CHECK(!s.closedCopy || pc::closeAsRestoredCopy(*y.store));
        for (const char* name : {"song.mid", "song.mgproj", "song.json"}) {
            const auto file = dir / s.name / name;
            fs::create_directories(file.parent_path());
            fs::remove(file);
            const auto r = y.run({"studio", "snapshot", "--project", "p", "--out", mg::pathToUtf8(file)});
            SAYS(r.code == 0 && fs::exists(file), r);
            SAYS(r.out.find("private_parts: ") != std::string::npos, r);
        }
        auto back = mg::loadProject(mg::pathToUtf8(dir / s.name / "song.mgproj"));
        CHECK(back.ok() && mg::hasPrivateMarks(back.value()));
        if (!exe.empty()) {
            const auto out = dir / s.name / "by-program.mid";
            fs::remove(out);
            const auto e = runExe(exe, {"export", mg::pathToUtf8(dir / s.name / "song.mgproj"), "--out", mg::pathToUtf8(out)}, dir / s.name / "by-program.err");
            if (e.code != 0 || !fs::exists(out) || e.err.find("private_parts: song.mgproj") == std::string::npos)
                std::fprintf(stderr, "midigenesis export (%s): exit %d, file %d, stderr: %s\n", s.name, e.code, fs::exists(out) ? 1 : 0, e.err.substr(0, 400).c_str());
            CHECK(e.code == 0 && fs::exists(out));
            CHECK(e.err.find("private_parts: song.mgproj") != std::string::npos);
        }
        const auto looked = y.run({"studio", "snapshot", "--project", "p"});  // no file, no warning
        SAYS(looked.code == 0 && looked.out.find("private_parts: ") == std::string::npos, looked);
    }
    Yard y(pc::song());
    fs::remove(dir / "open.mid");
    const auto r = y.run({"studio", "snapshot", "--project", "p", "--out", mg::pathToUtf8(dir / "open.mid")});
    SAYS(r.code == 0 && r.out.find("private_parts") == std::string::npos, r);
    if (!exe.empty()) {  // an unmarked song: the program says nothing
        const auto open = dir / "open.mgproj";
        fs::remove(open);
        const auto saved = y.run({"studio", "snapshot", "--project", "p", "--out", mg::pathToUtf8(open)});
        SAYS(saved.code == 0 && fs::exists(open), saved);
        const auto e = runExe(exe, {"export", mg::pathToUtf8(open), "--out", mg::pathToUtf8(dir / "open-by-program.mid")}, dir / "open-by-program.err");
        CHECK(e.code == 0 && e.err.find("private_parts") == std::string::npos);
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(private_routes_cli_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (argc < 3 || (which != "r8_critique" && which != "r9_plan_file" && which != "form_review" && which != "export")) {
        std::fprintf(stderr, "usage: private_routes_cli_check r8_critique|r9_plan_file|form_review|export FOLDER [MIDIGENESIS]\n");
        return 2;
    }
    const fs::path dir = mg::pathFromUtf8(argv[2]);
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    const std::string exe = argc > 3 ? argv[3] : "";
    if (which == "r8_critique" ? critique(dir) : which == "export" ? exported(dir, exe) : which == "form_review" ? formReview() : planFile(dir)) return 1;
    std::printf("private_routes_cli_check %s: OK\n", which.c_str());
    return 0;
}
