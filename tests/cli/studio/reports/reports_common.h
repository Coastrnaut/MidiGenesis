#pragma once
// Shared by the report tests (MG-2992, 3038, 3039, 3048, 3050): the studio commands in this process on songs in memory. No provider, no
// network, no file outside the scratch folder given by CTest.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

namespace reports {

namespace fs = std::filesystem;
namespace st = mg::studio;
namespace ws = mg::ws;
using mg::Json;

inline int failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++reports::failures;                                                              \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

struct Answer {
    int code = -1;
    std::string out;
    Json env;
    const Json& result() const { return env["result"]; }
    std::string error() const { return env["error"]["code"].asString(); }
    std::string text() const { return "exit " + std::to_string(code) + " " + out.substr(0, 900); }
};

// A song workspace in memory; `studio` runs a command on it.
struct Song {
    std::shared_ptr<ws::MemoryWorkspaceStore> store = std::make_shared<ws::MemoryWorkspaceStore>();
    explicit Song(const mg::Composition& c) {
        (void)ws::WorkspaceService::create(*store, "Reports").value();
        save(c, "first notes");
    }
    ws::WorkspaceService service() { return ws::WorkspaceService::open(*store).value(); }
    ws::Snapshot head(const std::string& branch = "main") { return service().snapshot(branch).value(); }
    mg::Composition notes(const std::string& branch = "main") { return head(branch).envelope.score; }
    std::string save(const ws::RevisionEnvelope& e, const std::string& reason, const std::string& branch = "main",
                     ws::ChangeKind kind = ws::ChangeKind::ManualEdit) {
        auto svc = service();
        ws::ChangeRequest req{branch, svc.snapshot(branch).value().token.str(), e, kind, reason, "song", {}};
        const auto done = svc.commit(req, kind == ws::ChangeKind::AgentPatch ? ws::Actor::agent("lead_specialist") : ws::Actor::user());  // the service takes agent_patch only from an agent
        EXPECT(done.ok(), "the change '" + reason + "' is stored" + (done.ok() ? std::string() : ": " + done.error().code + " " + done.error().message));
        return done.ok() ? done->revision.str() : std::string();
    }
    std::string save(const mg::Composition& c, const std::string& reason, const std::string& branch = "main",
                     ws::ChangeKind kind = ws::ChangeKind::ManualEdit) {
        return save(ws::envelopeFromScore(c).value(), reason, branch, kind);
    }
    std::string edit(const std::string& reason, const std::function<void(mg::Composition&)>& change, const std::string& branch = "main",
                     ws::ChangeKind kind = ws::ChangeKind::ManualEdit) {
        mg::Composition c = notes(branch);
        change(c);
        return save(c, reason, branch, kind);
    }
    std::size_t versions() { return service().graph().value().records().size(); }
    std::size_t events() { return store->read().value()->events(100000).value().size(); }

    Answer studio(std::vector<std::string> args) {
        st::Host host;
        host.program = "reports_check";
        host.openProject = [this](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
            st::ProjectAccess a;
            a.store = store;
            return a;
        };
        args.insert(args.begin(), "studio");
        for (const char* a : {"--project", "p", "--json"}) args.push_back(a);
        std::ostringstream out, err;
        std::istringstream in;
        Answer r;
        r.code = st::run(args, host, out, err, in);
        r.out = out.str();
        if (auto j = Json::parse(r.out); j.ok()) r.env = j.value();
        return r;
    }
};

inline mg::Track& addTrack(mg::Composition& c, const std::string& name, mg::TrackRole role) {
    mg::Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = role == mg::TrackRole::Drums ? mg::kPercussionChannel : static_cast<int>(c.tracks.size());
    c.tracks.push_back(t);
    return c.tracks.back();
}
// `perBar` equal notes in every bar from `first` to `last` (1-based, both included, 4/4).
inline void play(mg::Composition& c, std::size_t track, int first, int last, int perBar, int pitch) {
    const mg::Tick bar = c.timeMap.ticksPerBar(0);
    for (int b = first - 1; b < last; ++b)
        for (int i = 0; i < perBar; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = b * bar + i * bar / perBar;
            n.duration = bar / perBar;
            n.pitch = pitch + (b + i) % 3;
            c.tracks[track].notes.push_back(n);
        }
}
// A major chord that lasts the whole bar.
inline void addChord(mg::Composition& c, int bar, int root) {
    mg::ChordEvent e;
    e.start = c.timeMap.barToTick(bar - 1);
    e.duration = c.timeMap.ticksPerBar(bar - 1);
    e.root = root;
    e.pitchClasses = {root % 12, (root + 4) % 12, (root + 7) % 12};
    c.chords.push_back(e);
}

inline std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}
inline fs::path freshFolder(const fs::path& p) {
    std::error_code ec;
    fs::remove_all(p, ec);
    fs::create_directories(p, ec);
    return p;
}

// Prints "<program>: OK <mode>" when nothing failed.
inline int finish(const char* program, const std::string& mode) {
    if (failures) return 1;
    std::printf("%s: OK %s\n", program, mode.c_str());
    return 0;
}

}  // namespace reports
