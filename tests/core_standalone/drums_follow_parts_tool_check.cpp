// MG-3830 backlog.cap_0477c.drums_follow_parts_routes: the tool song.compose_draft with drums_follow_parts composes the
// song that `generate --drums-follow-parts` composes for the same request (the engine's composeSong on that request).
//   1. on: every track of the draft (no revision round) has the starts and pitches of that song, the result says so, and
//      main is untouched. Durations are not compared: the workflow cuts a note at its section's end in every song.
//   2. off: leaving the field out and giving false both store the draft of the song without the rule.
//   3. planted: a route that ignores the switch (the draft made without the field) is caught by the same comparison.
//   4. a value that is not true or false is refused and no branch is written.
// Offline, in memory, no provider. Usage: drums_follow_parts_tool_check.
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>

#include "midigenesis/generators/song.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

using Onsets = std::map<std::string, std::set<std::pair<Tick, int>>>;

Onsets onsets(const Composition& c) {
    Onsets out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) out[t.name].insert({n.start, n.pitch});
    return out;
}

// How many (track, start, pitch) are in only one of the two songs.
std::size_t differences(const Onsets& a, const Onsets& b) {
    std::size_t n = 0;
    for (const auto& [from, to] : {std::pair(&a, &b), std::pair(&b, &a)})
        for (const auto& [track, notes] : *from) {
            const auto other = to->find(track);
            for (const auto& x : notes) n += other == to->end() || !other->second.contains(x) ? 1 : 0;
        }
    return n;
}

struct Harness {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<mcp::McpServer> server;
    Harness() {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        mcp::ToolRegistry r;
        mcp::registerSongWorkspaceTools(r);
        mcp::ServerOptions o;
        o.songWorkspace = &*svc;
        (void)o.permissions.grantFromLaunch("candidate.write");
        server.emplace(std::move(r), std::move(o));
    }
    Json compose(const Json& drums) {
        Json a = Json::object();
        a["preset"] = Json("pop");
        a["form"] = Json("verse:8,chorus:8");
        a["seed"] = Json(23);
        a["title"] = Json("Follow");
        a["critique_rounds"] = Json(0);
        if (!drums.isNull()) a["drums_follow_parts"] = drums;
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        Json params = Json::object();
        params["name"] = Json("song.compose_draft");
        params["arguments"] = std::move(a);
        params["_meta"] = meta;
        Json msg = Json::object();
        msg["jsonrpc"] = Json("2.0");
        msg["id"] = Json(1);
        msg["method"] = Json("tools/call");
        msg["params"] = std::move(params);
        return *server->handle(msg);
    }
};

bool refused(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }

struct Draft {
    Onsets notes;
    std::string note;
    bool ok = false, mainUntouched = false;
};
Draft draft(const Json& drums) {
    Draft d;
    Harness h;
    const auto before = h.svc->snapshot("main").take();
    const Json r = h.compose(drums);
    if (refused(r)) {
        std::fprintf(stderr, "refused: %s\n", r.dump().c_str());
        return d;
    }
    const Json& out = r["result"]["structuredContent"];
    d.note = out["note"].asString();
    auto head = h.svc->snapshot(out["proposal_branch"].asString());
    if (!head.ok()) return d;
    d.notes = onsets(head.value().envelope.score);
    d.mainUntouched = h.svc->snapshot("main").take().revision.id == before.revision.id;
    d.ok = true;
    return d;
}

}  // namespace

MG_TEST_MAIN(drums_follow_parts_tool_check) {
    gen::ComposeRequest q;
    q.title = "Follow";
    q.preset = "pop";
    q.form = "verse:8,chorus:8";
    q.seed = 23;
    const auto plain = gen::composeSong(q);
    q.drumsFollowParts = true;
    const auto follow = gen::composeSong(q);
    CHECK(plain.ok() && follow.ok());
    const Onsets wantPlain = onsets(plain.value()), wantFollow = onsets(follow.value());
    const std::size_t changed = differences(wantPlain, wantFollow);
    CHECK(changed > 0);  // the request shows the rule

    const Draft on = draft(Json(true)), absent = draft(Json()), off = draft(Json(false));
    CHECK(on.ok && absent.ok && off.ok);
    CHECK(on.mainUntouched && absent.mainUntouched && off.mainUntouched);
    const std::size_t onDiff = differences(on.notes, wantFollow), offDiff = differences(absent.notes, wantPlain);
    if (onDiff || offDiff) std::fprintf(stderr, "notes that differ from the command's song: on %zu, off %zu\n", onDiff, offDiff);
    CHECK(onDiff == 0 && offDiff == 0);
    CHECK(differences(off.notes, absent.notes) == 0 && off.note == absent.note);
    CHECK(on.note.find("drums_follow_parts") != std::string::npos && absent.note.find("drums_follow_parts") == std::string::npos);
    // Planted: a tool that ignores the switch stores the draft without the rule.
    CHECK(differences(absent.notes, wantFollow) == changed);

    Harness h;
    const auto branches = h.svc->branches().value().size();
    CHECK(refused(h.compose(Json("yes"))) && refused(h.compose(Json(1))));
    CHECK(h.svc->branches().value().size() == branches);

    std::size_t notes = 0;
    for (const auto& [track, set] : on.notes) notes += set.size();
    std::printf("drums_follow_parts_tool_check: OK (%zu notes compared, %zu differ from the song without the rule)\n", notes, changed);
    return 0;
}
