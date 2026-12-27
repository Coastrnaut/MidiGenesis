// MG-1642 AC-5 (backlog.cap_0230.ac05_compare_two_versions_by_id): the studio can name a version, list branches and
// compare two versions chosen by id, and the comparison uses exactly those two versions (never the newest one).
// Qt-free; links mg_studio_cli and mg_core; in-process `studio` calls on a memory workspace (pattern of
// tests/cli/studio/branch/studio_branch_core_check.cpp). Seven versions v1..v7 on main, each a different score:
// nameVersion(v5, "first chorus"); branches() lists main; diffVersions(v3 id, v5 id) reports the content fingerprints of
// v3 and v5 (not v7's); by the name "first chorus" the same; `studio branch diff --from <v3> --to <v5> --json` the same
// hashes; `studio branch list` names main; an unknown id is refused naming it with no result; nothing is written.
// Planted fault (g) (the `to` side resolved to the branch head instead of the given id) fails this check.
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/version_diff.h"
#include "studio_core.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using mg::Json;
using namespace mg::ws;
namespace st = mg::studio;

std::shared_ptr<MemoryWorkspaceStore> g_store;

st::Host host() {
    st::Host h;
    h.program = "compare_by_id_check";
    h.openProject = [](const std::string& dir, bool, bool) -> mg::Result<st::ProjectAccess> {
        if (dir != "song") return mg::Error{"ws.cli.not_found", "no such test project"};
        st::ProjectAccess a;
        a.store = g_store;
        return a;
    };
    return h;
}

Json studio(std::vector<std::string> words, int* code = nullptr) {
    std::vector<std::string> args = {"studio"};
    for (auto& w : words) args.push_back(w);
    args.push_back("--project");
    args.push_back("song");
    args.push_back("--json");
    std::ostringstream out, err;
    std::istringstream in;
    const int rc = st::run(args, host(), out, err, in);
    if (code) *code = rc;
    auto j = Json::parse(out.str());
    return j.ok() ? j.value() : Json();
}

std::string hashOf(WorkspaceService& s, const RevisionId& rev) {
    auto snap = s.snapshotAt(rev.str());
    if (!snap.ok()) return {};
    auto enc = encodeEnvelope(snap->envelope);
    return enc.ok() ? enc->contentHash() : std::string();
}

std::string stateOf(WorkspaceStore& store) {
    auto rd = store.read();
    std::string out = "seq=" + std::to_string(rd.value()->maxSequence().value());
    out += ";events=" + std::to_string(rd.value()->events(100000).value().size());
    out += ";decisions=" + std::to_string(rd.value()->decisions(100000).value().size());
    return out;
}

int run() {
    g_store = std::make_shared<MemoryWorkspaceStore>();
    auto svc = WorkspaceService::create(*g_store, "Compare");
    CHECK(svc.ok());
    auto& s = svc.value();
    std::vector<RevisionId> v;  // v[1]..v[7]
    v.push_back(RevisionId{});
    for (int i = 1; i <= 7; ++i) {
        auto snap = s.snapshot("main");
        CHECK(snap.ok());
        mg::Composition score = snap->envelope.score;
        if (score.tracks.empty()) {
            mg::Track t;
            t.id = score.allocateId();
            t.name = "Keys";
            score.tracks.push_back(t);
        }
        mg::Note n;
        n.id = score.allocateId();
        n.start = i * 1920;
        n.duration = 480;
        n.pitch = 60 + i;
        score.tracks[0].notes.push_back(n);
        score.tracks[0].sortEvents();
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = snap->token.str();
        r.proposed = envelopeFromScore(score).take();
        r.kind = ChangeKind::ManualEdit;
        r.reason = "v" + std::to_string(i);
        auto c = s.commit(r, Actor::user());
        CHECK(c.ok());
        v.push_back(c->revision);
    }
    const std::string h3 = hashOf(s, v[3]), h5 = hashOf(s, v[5]), h7 = hashOf(s, v[7]);
    CHECK(!h3.empty() && !h5.empty() && !h7.empty());
    CHECK(h3 != h5 && h5 != h7 && h3 != h7);
    CHECK(s.nameVersion(v[5].str(), "first chorus", Actor::user()).ok());
    auto branches = s.branches();
    CHECK(branches.ok() && branches->size() == 1 && branches->front().name == "main");
    const std::string before = stateOf(*g_store);

    // Core: by id, then by name.
    auto byId = diffVersions(s, v[3].str(), v[5].str());
    CHECK(byId.ok());
    CHECK(byId->fromHash == h3);
    CHECK(byId->toHash == h5);
    CHECK(byId->toHash != h7 && byId->fromHash != h7);
    auto byName = diffVersions(s, v[3].str(), "first chorus");
    CHECK(byName.ok());
    CHECK(byName->fromHash == h3 && byName->toHash == h5);
    CHECK(byName->notes == byId->notes);
    // Unknown id: refused naming it, no fallback.
    // A well-formed id the song never held: version 3's id with the first digit of its time stamp changed, thousands of years
    // away. (Ids made in one millisecond can be consecutive numbers, so a changed last digit can be another version's id.)
    std::string unknown = v[3].str();
    unknown[4] = unknown[4] == '7' ? '6' : '7';
    auto missing = diffVersions(s, v[3].str(), unknown);
    if (!CODE(missing, "ws.diff.unknown")) {  // say what was asked and what came back
        std::fprintf(stderr, "unknown id asked for: %s\n", unknown.c_str());
        for (std::size_t i = 1; i < v.size(); ++i) std::fprintf(stderr, "version %d: %s\n", static_cast<int>(i), v[i].str().c_str());
        if (missing.ok()) std::fprintf(stderr, "result: a comparison of %s with %s\n", missing->fromHash.c_str(), missing->toHash.c_str());
        else std::fprintf(stderr, "result: %s: %s\n", missing.error().code.c_str(), missing.error().message.c_str());
    }
    CHECK(CODE(missing, "ws.diff.unknown"));
    CHECK(missing.error().message.find(unknown) != std::string::npos);

    // The studio command line: branch list, then branch diff by id.
    int rc = -1;
    Json list = studio({"branch", "list"}, &rc);
    CHECK(rc == 0);
    CHECK(list.dump().find("\"main\"") != std::string::npos);
    Json cli = studio({"branch", "diff", "--from", v[3].str(), "--to", v[5].str()}, &rc);
    CHECK(rc == 0);
    CHECK(cli["result"]["from_hash"].asString() == h3);
    CHECK(cli["result"]["to_hash"].asString() == h5);
    Json cliMissing = studio({"branch", "diff", "--from", v[3].str(), "--to", unknown}, &rc);
    CHECK(rc != 0);
    CHECK(cliMissing["error"]["code"].asString() == "ws.diff.unknown");
    CHECK(!cliMissing["result"].isObject());
    CHECK(stateOf(*g_store) == before);  // comparing writes nothing
    return 0;
}

}  // namespace

MG_TEST_MAIN(compare_by_id_check) {
    if (run() != 0) return 1;
    std::printf("compare_by_id_check: OK\n");
    return 0;
}
