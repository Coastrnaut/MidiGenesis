// MG-2443 (extends MG-331) Qt-free check, backlog.r8_170.ac01: an assistant merge or promotion through the MCP song tools,
// followed by closing and reopening the song, leaves the person's recorded song consent unchanged (same grants, same
// anchor, the consent store file byte-identical); refused merges change nothing; a song without consent gains none; the
// tool list offers no consent tool and a "consent" argument is refused. Links mg_mcp (and through it only mg_core).
// The song lives in MemoryWorkspaceStore and the consent store in a fresh temporary folder named explicitly, never the
// person's own store. No provider, no network.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <random>
#include <set>
#include <sstream>
#include <string>

#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace mcp = mg::mcp;
namespace fs = std::filesystem;

Composition song(int bar1, int bar2) {
    Composition c;
    Section s;
    s.label = "verse";
    s.type = "verse";
    s.startBar = 0;
    s.bars = 4;
    c.sections.push_back(s);
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int bar = 0; bar < 4; ++bar) {
        Note n;
        n.id = c.allocateId();
        n.start = bar * 1920;
        n.duration = 960;
        n.pitch = 60 + bar + (bar == 1 ? bar1 : 0) + (bar == 2 ? bar2 : 0);
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

bool commitScore(ws::WorkspaceService& svc, const std::string& branch, const Composition& score) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return false;
    ws::ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    r.proposed = ws::envelopeFromScore(score).value();
    r.kind = ws::ChangeKind::ManualEdit;
    r.reason = "fixture edit";
    return svc.commit(r, ws::Actor::user()).ok();
}

std::string readBytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

fs::path freshTempDir() {
    std::random_device rd;
    std::ostringstream name;
    name << "mg2443-" << std::hex << rd() << rd();
    fs::path dir = fs::temp_directory_path() / name.str();
    for (const char* sub : {"merge", "promote", "none"}) fs::create_directories(dir / sub);
    return dir;
}

struct Harness {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<mcp::McpServer> server;
    std::string candidateRev, candidateHash;
    int id = 1;

    explicit Harness(bool grant) {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        mcp::ToolRegistry r;
        mcp::registerSongWorkspaceTools(r);
        if (grant) mcp::registerSongMergeTools(r);
        mcp::ServerOptions o;
        o.songWorkspace = &*svc;
        if (grant) {
            (void)o.permissions.grant("project.mutate");
            o.songMergeTarget = std::string("main");
        }
        server.emplace(std::move(r), std::move(o));
    }
    bool buildMerge() {
        return commitScore(*svc, "main", song(0, 0)) && svc->createBranch("idea", ws::BranchKind::Draft, "main", ws::Actor::user()).ok() &&
               commitScore(*svc, "idea", song(5, 0)) && commitScore(*svc, "main", song(0, 3));
    }
    bool buildCandidate() {
        if (!commitScore(*svc, "main", song(0, 0))) return false;
        auto head = svc->snapshot("main");
        if (!head.ok()) return false;
        auto saved = ws::saveCandidate(*svc, head.value(), "assistant/c", ws::envelopeFromScore(song(5, 0)).value(), "assistant", "assistant candidate");
        if (!saved.ok()) return false;
        candidateRev = saved->revision.str();
        candidateHash = saved->hash;
        return true;
    }
    Json rpc(const char* method, Json params) {
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        params["_meta"] = meta;
        Json msg = Json::object();
        msg["jsonrpc"] = Json("2.0");
        msg["id"] = Json(id++);
        msg["method"] = Json(method);
        msg["params"] = std::move(params);
        return *server->handle(msg);
    }
    Json call(const char* tool, Json arguments) {
        Json p = Json::object();
        p["name"] = Json(tool);
        p["arguments"] = std::move(arguments);
        return rpc("tools/call", std::move(p));
    }
    std::set<std::string> toolNames() {
        std::set<std::string> n;
        const Json r = rpc("tools/list", Json::object());
        if (!r["result"]["tools"].isArray()) std::fprintf(stderr, "tools/list: %s\n", r.dump().c_str());
        for (const auto& t : r["result"]["tools"].asArray()) n.insert(t["name"].asString());
        return n;
    }
    std::string mainHead() { return svc->snapshot("main").take().revision.id.str(); }
    std::string mainToken() { return svc->snapshot("main").take().token.str(); }
    // Close and reopen the song from the same storage.
    bool reopen() {
        server.reset();
        svc.reset();
        auto o = ws::WorkspaceService::open(store);
        if (!o.ok()) return false;
        svc.emplace(std::move(o).take());
        return true;
    }
};

bool isError(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }

Json mergeArgs(const std::string& into, const std::string& base) {
    Json a = Json::object();
    a["from"] = Json("idea");
    a["into"] = Json(into);
    a["base_revision"] = Json(base);
    a["apply"] = Json(true);
    return a;
}

struct Recorded {
    std::optional<ws::ConsentGrant> mock, replay;
    std::string anchor, bytes;
};

bool sameGrant(const std::optional<ws::ConsentGrant>& a, const std::optional<ws::ConsentGrant>& b) {
    if (a.has_value() != b.has_value()) return false;
    if (!a) return true;
    return a->kind == b->kind && a->project == b->project && a->anchor == b->anchor && a->scope == b->scope && a->actor == b->actor &&
           a->recordedAt == b->recordedAt && a->source == b->source;
}

// Read-only snapshot of the song's consent: lookups without import, so reading writes nothing.
std::optional<Recorded> snapshotConsent(ws::ConsentStoreFile& store, ws::WorkspaceService& svc) {
    Recorded r;
    const ws::UtcTime at = ws::parseUtc("2026-12-22T12:00:00.000Z").value();
    auto m = ws::findSongConsent(store, svc, "mock", false, at);
    auto p = ws::findSongConsent(store, svc, "replay", false, at);
    auto a = ws::songConsentAnchor(svc);
    if (!m.ok() || !p.ok() || !a.ok()) return std::nullopt;
    r.mock = m.value();
    r.replay = p.value();
    r.anchor = a.value().value_or(std::string());
    r.bytes = readBytes(store.path());
    return r;
}

// Oracle: the consent after the assistant's action equals the consent before it.
bool unchanged(const Recorded& before, const Recorded& after) {
    return sameGrant(before.mock, after.mock) && sameGrant(before.replay, after.replay) && before.anchor == after.anchor && before.bytes == after.bytes;
}

std::optional<Recorded> recordBoth(ws::ConsentStoreFile& store, ws::WorkspaceService& svc) {
    const ws::UtcTime at = ws::parseUtc("2026-12-22T10:00:00.000Z").value();
    if (!ws::recordSongConsent(store, svc, "mock", "cli", at).ok()) return std::nullopt;
    if (!ws::recordSongConsent(store, svc, "replay", "cli", at).ok()) return std::nullopt;
    auto r = snapshotConsent(store, svc);
    if (!r || !r->mock || !r->replay || r->anchor.size() != 32 || r->bytes.empty()) return std::nullopt;
    return r;
}

int checkMergeAndReopen(const fs::path& dir) {
    ws::ConsentStoreFile store(dir / "merge" / "consent-store.json");
    Harness h(true);
    CHECK(h.buildMerge());
    const auto before = recordBoth(store, *h.svc);
    CHECK(before.has_value());

    // Refused merges first: a stale token and a target other than the granted branch change nothing.
    const std::string head = h.mainHead();
    const std::string ideaToken = h.svc->snapshot("idea").take().token.str();
    CHECK(isError(h.call("song.merge", mergeArgs("main", ideaToken))));
    CHECK(isError(h.call("song.merge", mergeArgs("idea", h.mainToken()))));
    CHECK(h.mainHead() == head);
    auto afterRefused = snapshotConsent(store, *h.svc);
    CHECK(afterRefused && unchanged(*before, *afterRefused));

    // A "consent" argument is refused by the closed schema, nothing written.
    Json withConsent = mergeArgs("main", h.mainToken());
    withConsent["consent"] = Json(std::string("revoke"));
    CHECK(isError(h.call("song.merge", withConsent)));
    CHECK(h.mainHead() == head);

    // The assistant's merge under the person's grant, then close and reopen.
    auto ap = h.call("song.merge", mergeArgs("main", h.mainToken()));
    CHECK(!isError(ap));
    CHECK(ap["result"]["structuredContent"]["applied"].asBool(false));
    const std::string merged = ap["result"]["structuredContent"]["result"]["revision"].asString();
    CHECK(h.mainHead() == merged && merged != head);
    auto afterMerge = snapshotConsent(store, *h.svc);
    CHECK(afterMerge && unchanged(*before, *afterMerge));
    CHECK(h.reopen());
    CHECK(h.mainHead() == merged);
    auto afterReopen = snapshotConsent(store, *h.svc);
    CHECK(afterReopen && unchanged(*before, *afterReopen));

    // Planted fault: a changed consent anchor after the reopen must fail the oracle.
    CHECK(h.svc->setViewPreference(ws::kSongConsentScope, ws::kSongConsentAnchorKey, std::string(32, 'a')).ok());
    auto planted = snapshotConsent(store, *h.svc);
    const bool caught = planted && !unchanged(*before, *planted);
    std::printf("planted fault (anchor changed): %s\n", caught ? "caught" : "MISSED");
    CHECK(caught);
    std::printf("merge: grants mock+replay, anchor and %zu store bytes unchanged after merge and reopen\n", before->bytes.size());
    return 0;
}

int checkPromoteAndReopen(const fs::path& dir) {
    ws::ConsentStoreFile store(dir / "promote" / "consent-store.json");
    Harness h(true);
    CHECK(h.buildCandidate());
    const auto before = recordBoth(store, *h.svc);
    CHECK(before.has_value());
    Json a = Json::object();
    a["candidate_revision"] = Json(h.candidateRev);
    a["candidate_hash"] = Json(h.candidateHash);
    a["into"] = Json("main");
    a["base_revision"] = Json(h.mainToken());
    a["apply"] = Json(true);
    const std::string head = h.mainHead();
    auto ap = h.call("song.promote", a);
    CHECK(!isError(ap));
    CHECK(h.mainHead() != head);
    CHECK(h.reopen());
    auto after = snapshotConsent(store, *h.svc);
    CHECK(after && unchanged(*before, *after));
    std::printf("promote: grants unchanged after promotion and reopen\n");
    return 0;
}

int checkNoConsentGained(const fs::path& dir) {
    ws::ConsentStoreFile store(dir / "none" / "consent-store.json");
    Harness h(true);
    CHECK(h.buildMerge());
    CHECK(!isError(h.call("song.merge", mergeArgs("main", h.mainToken()))));
    CHECK(h.reopen());
    auto after = snapshotConsent(store, *h.svc);
    CHECK(after && !after->mock && !after->replay && after->anchor.empty() && !fs::exists(store.path()));
    std::printf("none: a song without consent gains none\n");
    return 0;
}

int checkNoConsentTool() {
    for (bool grant : {false, true}) {
        Harness h(grant);
        CHECK(h.buildMerge());
        const auto names = h.toolNames();
        CHECK(!names.empty() && names.count("song.info"));
        CHECK(names.count("song.merge") == (grant ? 1u : 0u));
        for (const auto& n : names) CHECK(n.find("consent") == std::string::npos);
    }
    std::printf("tools: no consent tool with or without the merge grant\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN(mg2443_consent_merge_check) {
    const fs::path dir = freshTempDir();
    int rc = checkMergeAndReopen(dir);
    if (rc == 0) rc = checkPromoteAndReopen(dir);
    if (rc == 0) rc = checkNoConsentGained(dir);
    if (rc == 0) rc = checkNoConsentTool();
    std::error_code ec;
    fs::remove_all(dir, ec);
    if (rc != 0) return rc;
    std::printf("mg2443_consent_merge_check: OK\n");
    return 0;
}
