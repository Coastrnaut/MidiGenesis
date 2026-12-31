// MG-4341: `studio private` on the command line, in process over a song in memory. Each case runs as a process of its own, because the
// program looks only once at who drives it: the test sets the environment markers of an assistant's session (or clears them).
// Cases: person assistant.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "../../core_standalone/private_canary.h"
#include "../../core_standalone/private_closed_copy.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/cli_driver.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/utc_time.h"
#include "studio_core.h"

using mg::Composition;
using mg::Json;
using mg::PrivateState;
namespace pc = private_canary;
namespace st = mg::studio;
namespace ws = mg::ws;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define SAYS(x, r) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d): exit %d %s %s\n", #x, __FILE__, __LINE__, (r).code, (r).out.substr(0, 900).c_str(), (r).err.substr(0, 300).c_str()); return 1; } } while (0)

namespace {

struct Run {
    int code = -1;
    std::string out, err;
    Json env;
    std::string error() const { return env["error"]["code"].asString(); }
    std::string message() const { return env["error"]["message"].asString(); }
    const Json& result() const { return env["result"]; }
};

struct Yard {
    std::shared_ptr<ws::MemoryWorkspaceStore> store = std::make_shared<ws::MemoryWorkspaceStore>();
    st::Host host;
    std::optional<std::string> typed = "yes";  // what the person types; nullopt: no terminal
    std::string asked;
    explicit Yard(const Composition& song) {
        auto made = ws::WorkspaceService::create(*store, "Yard");
        auto& svc = made.value();
        ws::ChangeRequest req{"main", svc.snapshot("main").value().token.str(), ws::envelopeFromScore(song).value(), ws::ChangeKind::ManualEdit, "song", "song", {}};
        auto done = svc.commit(req, ws::Actor::user());
        if (!done.ok()) std::fprintf(stderr, "commit: %s\n", done.error().message.c_str());
        host.program = "private_marks_cli_check";
        host.askPerson = [this](const std::string& question) {
            asked = question;
            return typed;
        };
        host.openProject = [s = store](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
            st::ProjectAccess a;
            a.store = s;
            return a;
        };
    }
    Run run(std::vector<std::string> args, bool json = true) {
        std::ostringstream out, err;
        std::istringstream in;
        args.insert(args.begin(), {"studio", "private"});
        args.insert(args.end(), {"--project", "p"});
        if (json) args.push_back("--json");
        Run r;
        r.code = st::run(args, host, out, err, in);
        r.out = out.str();
        r.err = err.str();
        if (auto j = Json::parse(r.out); j.ok()) r.env = j.value();
        return r;
    }
    mg::PrivateMarks marks() { return ws::WorkspaceService::open(*store).value().presentPrivateMarks().marks; }
};

int person() {
    const Composition song = pc::song();
    const std::string lead = std::to_string(song.tracks[0].id), bass = std::to_string(song.tracks[1].id), bird = std::to_string(song.tracks[2].id);
    CHECK(ws::environmentPath("MIDIGENESIS_STUDIO_SETTINGS").has_value());  // set by the test: a folder of its own, not the person's
    Yard y(song);
    auto r = y.run({"list"});
    SAYS(r.code == 0 && r.result()["state"].asString() == "none" && r.result()["marks"].size() == 0, r);
    SAYS(r.result()["ai"].asString() == "No part of this song is marked private.", r);

    // One mark of each kind; the answer says what the mark does and which records it can't know (MG-5354: never "no earlier send").
    r = y.run({"add", "--kind", "track", "--tracks", bird});
    SAYS(r.code == 0 && r.result()["mark"].asString() == "pm1" && r.result()["state"].asString() == "parts", r);
    SAYS(r.result()["notice"].asString().find("isn't encrypted") != std::string::npos, r);
    SAYS(r.result()["notice"].asString().ends_with("The records of a studio that was started with --profile aren't read here, so sends may be missing here."), r);
    SAYS(r.result()["notice"].asString().find("No earlier send") == std::string::npos, r);
    // MG-5354: a call that the studio's AI panel recorded in its data folder is an earlier send of this song too.
    const std::filesystem::path calls = ws::studioDataFolder() / "claude-cli" / "projects" / ws::WorkspaceService::open(*y.store).value().info().id.str() / "provider" / "claude-cli";
    std::filesystem::create_directories(calls);
    std::ofstream(calls / "calls.jsonl", std::ios::binary)
        << "{\"schema\":\"mg.studio_cli_call/1\",\"model\":\"model-panel\",\"started_at\":\"2026-12-01T10:00:00Z\",\"mock\":false}\n";
    r = y.run({"add", "--kind", "bars", "--start-bar", "8", "--end-bar", "12", "--tracks", lead + "," + bass});
    SAYS(r.code == 0 && r.result()["mark"].asString() == "pm2", r);
    SAYS(r.result()["notice"].asString().find("Sent earlier: 2026-12-01T10:00:00Z to Claude Code model-panel.") != std::string::npos, r);
    std::filesystem::remove(calls / "calls.jsonl");
    r = y.run({"add", "--kind", "bars", "--start-bar", "2", "--end-bar", "3"});
    SAYS(r.code == 0 && r.result()["mark"].asString() == "pm3", r);
    r = y.run({"add", "--kind", "section", "--section", "Chorus"});
    SAYS(r.code == 0 && r.result()["mark"].asString() == "pm4", r);
    r = y.run({"list"});
    SAYS(r.code == 0 && r.result()["marks"].size() == 4, r);
    const Json list = r.result()["marks"];
    SAYS(list.asArray()[0]["text"].asString() == std::string("track '") + pc::kTrackName + "'", r);
    SAYS(list.asArray()[1]["text"].asString() == "bars 9-12 on 'Lead', 'Bass'", r);
    SAYS(list.asArray()[2]["text"].asString() == "bar 3 on all tracks", r);
    SAYS(list.asArray()[3]["text"].asString() == "section 'Chorus', bars 17-24", r);
    SAYS(r.result()["ai"].asString().rfind("Not sent: ", 0) == 0, r);
    const auto plain = y.run({"list"}, false);  // readable for a person too
    SAYS(plain.code == 0 && plain.out.find("section 'Chorus', bars 17-24") != std::string::npos, plain);

    // Nothing is marked by a command that names something the song or the kind doesn't have.
    const std::vector<std::vector<std::string>> wrong{
        {"add", "--kind", "track", "--tracks", "999999"}, {"add", "--kind", "track"}, {"add", "--kind", "song", "--tracks", bird},
        {"add", "--kind", "section", "--section", "Nowhere"}, {"add", "--kind", "bars", "--start-bar", "5", "--end-bar", "5"},
        {"add", "--kind", "bars", "--start-bar", "24", "--end-bar", "26"}, {"add", "--kind", "bars", "--start-bar", "x", "--end-bar", "6"},
        {"add", "--kind", "section", "--section", "Verse", "--start-bar", "1", "--end-bar", "2"}, {"add", "--kind", "tune"}, {"add"}};
    for (const auto& args : wrong) {
        const auto no = y.run(args);
        SAYS(no.code != 0 && !no.error().empty(), no);
        CHECK(y.marks().marks.size() == 4);
    }

    // Removing asks first and names what an AI could get.
    r = y.run({"remove", "--mark", "pm1"});
    SAYS(r.code == 7 && r.error() == "private.confirm_required", r);
    SAYS(r.message().find(std::string("track '") + pc::kTrackName + "'") != std::string::npos, r);
    CHECK(y.marks().marks.size() == 4);
    r = y.run({"remove", "--mark", "pm9", "--confirm-visible-to-ai"});
    SAYS(r.code == 7 && r.error() == "private.no_mark", r);
    // A flag alone is no person: without a terminal, or with another answer, nothing changes, and the refusal names no command.
    y.typed = std::nullopt;
    for (const auto& args : std::vector<std::vector<std::string>>{{"remove", "--mark", "pm1", "--confirm-visible-to-ai"}, {"settle"}, {"settle", "--open-to-ai"}}) {
        r = y.run(args);
        SAYS(r.code == 7 && r.error() == "private.not_a_person" && r.message().find("window") != std::string::npos, r);
        SAYS(r.message().find("midigenesis") == std::string::npos && r.message().find("--") == std::string::npos, r);
        CHECK(y.marks().marks.size() == 4);
    }
    y.typed = "y";
    r = y.run({"remove", "--mark", "pm1", "--confirm-visible-to-ai"});
    SAYS(r.code == 7 && r.error() == "private.confirm_required" && y.marks().marks.size() == 4, r);
    y.typed = "yes";
    r = y.run({"remove", "--mark", "pm1", "--confirm-visible-to-ai"});
    CHECK(y.asked.find(pc::kTrackName) != std::string::npos);
    SAYS(r.code == 0 && r.result()["marks"].size() == 3, r);
    for (const auto& m : y.marks().marks) CHECK(m.id != "pm1");
    r = y.run({"add", "--kind", "song"});  // a number is never used twice
    SAYS(r.code == 0 && r.result()["mark"].asString() == "pm5" && r.result()["state"].asString() == "whole_song", r);
    r = y.run({"settle"});
    SAYS(r.code == 0 && r.result()["marks"].size() == 1 && r.result()["state"].asString() == "whole_song", r);

    // The song keeps who did it.
    auto reader = y.store->read();
    const auto events = reader.value()->events(100000);
    int removed = 0;
    for (const auto& e : events.value())
        if (e.kind == ws::kPrivateMarksRemovedEvent) {
            ++removed;
            CHECK(e.payload.find("\"interactive\":false") != std::string::npos && e.payload.find("\"driver\":\"") != std::string::npos);
        }
    CHECK(removed == 2);

    // Marks that can't be read: named as such, and settled as one mark on the whole song.
    Yard bad(pc::unreadable());
    r = bad.run({"list"});
    SAYS(r.code == 0 && r.result()["state"].asString() == "unreadable" && r.result()["ai"].asString().find("can't be read") != std::string::npos, r);
    r = bad.run({"add", "--kind", "track", "--tracks", bird});
    SAYS(r.code == 7 && r.error() == "private.unreadable", r);
    r = bad.run({"settle"});
    SAYS(r.code == 0 && r.result()["state"].asString() == "whole_song", r);
    CHECK(bad.marks().state == PrivateState::Whole);

    // A restored copy that is closed to AI: one command opens it. Another song has nothing to open.
    Yard restored(pc::song());
    r = restored.run({"settle", "--open-to-ai"});
    SAYS(r.code == 7 && r.error() == "private.no_mark", r);
    CHECK(pc::closeAsRestoredCopy(*restored.store));
    r = restored.run({"list"});
    SAYS(r.code == 0 && r.result()["ai"].asString().find("--open-to-ai") == std::string::npos, r);
    r = restored.run({"settle", "--open-to-ai"});
    SAYS(r.code == 0 && r.result()["state"].asString() == "none", r);
    CHECK(!restored.marks().any());
    return 0;
}

int assistant() {
    const Composition song = pc::song();
    Yard y(song);
    auto r = y.run({"add", "--kind", "track", "--tracks", std::to_string(song.tracks[2].id)});
    SAYS(r.code == 0 && y.marks().marks.size() == 1, r);
    for (const auto& args : std::vector<std::vector<std::string>>{{"remove", "--mark", "pm1", "--confirm-visible-to-ai"}, {"settle"}}) {
        r = y.run(args);
        SAYS(r.code == 7 && r.error() == "private.not_a_person", r);
        CHECK(y.marks().marks.size() == 1 && y.marks().state == PrivateState::Some);
    }
    Yard bad(pc::unreadable());
    r = bad.run({"settle"});
    SAYS(r.code == 7 && r.error() == "private.not_a_person", r);
    CHECK(bad.marks().state == PrivateState::Unreadable);
    Yard restored(pc::song());
    CHECK(pc::closeAsRestoredCopy(*restored.store));
    r = restored.run({"settle", "--open-to-ai"});
    SAYS(r.code == 7 && r.error() == "private.not_a_person" && restored.marks().uncheckedCopy, r);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(private_marks_cli_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which != "person" && which != "assistant") {
        std::fprintf(stderr, "usage: private_marks_cli_check person|assistant\n");
        return 2;
    }
    const bool agent = ws::detectedCliDriver() == ws::CliDriver::AgentSession;
    if (agent != (which == "assistant")) {
        std::fprintf(stderr, "the environment doesn't say '%s'\n", which.c_str());
        return 1;
    }
    if (which == "person" ? person() : assistant()) return 1;
    std::printf("private_marks_cli_check %s: OK\n", which.c_str());
    return 0;
}
