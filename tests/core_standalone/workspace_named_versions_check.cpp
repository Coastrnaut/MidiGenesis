// Qt-free named versions check (MG-380): links only mg_core and runs in every preset including core-only.
// Names given to head, older and draft versions are compared after every step with a hand-written oracle list and
// after reopening the store; resolving returns exactly the recorded content even after further edits; an active name is
// never moved (case and space variants included); remove-then-name keeps both decisions in history; invalid,
// unauthorized, read-only and failed attempts store nothing; damaged named content is reported, never substituted.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Names";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + offset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

mg::Result<CommitResult> edit(WorkspaceService& s, const std::string& branch, int offset) {
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = s.snapshot(branch)->token.str();
    r.proposed = envelopeFromScore(scoreWith(offset)).value();
    r.reason = "edit";
    return s.commit(r, Actor::user());
}

struct Want {
    std::string name;
    RevisionId revision;
};

int same(WorkspaceService& s, const std::vector<Want>& want, const char* where) {
    auto list = s.namedVersions();
    if (!list.ok() || list->size() != want.size()) {
        std::fprintf(stderr, "%s: %zu names, expected %zu\n", where, list.ok() ? list->size() : 0, want.size());
        return 1;
    }
    for (std::size_t i = 0; i < want.size(); ++i) {
        const auto& n = list.value()[i];
        if (n.name != want[i].name || n.revision != want[i].revision || n.author != "user" ||
            n.envelopeHash != s.snapshotAt(want[i].revision.str())->revision.envelopeHash) {
            std::fprintf(stderr, "%s: entry %zu differs ('%s')\n", where, i, n.name.c_str());
            return 1;
        }
    }
    return 0;
}

int checkNamesPersistAndResolve() {
    MemoryWorkspaceStore store;
    std::vector<RevisionId> v;
    std::vector<Want> want;
    {
        auto svc = WorkspaceService::create(store, "Names");
        CHECK(svc.ok());
        auto& s = svc.value();
        v.push_back(s.snapshot("main")->revision.id);
        for (int i = 0; i < 3; ++i) v.push_back(edit(s, "main", i)->revision);  // v[1..3]
        CHECK(s.createBranch("draft", BranchKind::Draft, v[2].str(), Actor::user()).ok());
        v.push_back(edit(s, "draft", 9)->revision);  // v[4] on the draft
        CHECK(same(s, want, "empty") == 0);
        // Head, older and draft versions; two names on one version; names keep their typed form (trimmed).
        auto a = s.nameVersion(v[1].str(), "  First idea  ", Actor::user());
        CHECK(a.ok() && a->name == "First idea" && a->revision == v[1]);
        want.push_back({"First idea", v[1]});
        CHECK(s.nameVersion(v[3].str(), "Chorus works", Actor::user()).ok());
        want.push_back({"Chorus works", v[3]});
        CHECK(s.nameVersion(v[4].str(), "Sent to band 1 Dec", Actor::user()).ok());
        want.push_back({"Sent to band 1 Dec", v[4]});
        CHECK(s.nameVersion(v[3].str(), "Refrain - \xc3\xa9t\xc3\xa9 version", Actor::user()).ok());  // non-ASCII label
        want.push_back({"Refrain - \xc3\xa9t\xc3\xa9 version", v[3]});
        CHECK(same(s, want, "named") == 0);
        // Further edits do not change what the names mean.
        CHECK(edit(s, "main", 20).ok() && edit(s, "draft", 21).ok());
        CHECK(same(s, want, "after edits") == 0);
        auto snap = s.snapshotNamed("first IDEA");  // ASCII case-insensitive lookup
        CHECK(snap.ok() && snap->revision.id == v[1] && snap->revision.envelopeHash == s.snapshotAt(v[1].str())->revision.envelopeHash);
        CHECK(mg::toJson(snap->envelope.score).dump() == mg::toJson(scoreWith(0)).dump());
        CHECK(s.findVersionName("CHORUS WORKS")->revision == v[3]);
        // An active name is never moved: case and space variants are the same name.
        CHECK(CODE(s.nameVersion(v[2].str(), "Chorus works", Actor::user()), "ws.version.exists"));
        CHECK(CODE(s.nameVersion(v[2].str(), " chorus WORKS ", Actor::user()), "ws.version.exists"));
        CHECK(CODE(s.nameVersion(v[3].str(), "Chorus works", Actor::user()), "ws.version.exists"));
        CHECK(same(s, want, "refused reuse") == 0);
        // Remove then name: both decisions are kept; the version itself remains.
        CHECK(s.removeVersionName("chorus works", Actor::user()).ok());
        want.erase(want.begin() + 1);
        CHECK(same(s, want, "removed") == 0);
        CHECK(s.snapshotAt(v[3].str()).ok());
        CHECK(CODE(s.findVersionName("Chorus works"), "ws.version.unknown"));
        CHECK(CODE(s.removeVersionName("Chorus works", Actor::user()), "ws.version.unknown"));
        CHECK(s.nameVersion(v[2].str(), "Chorus works", Actor::user()).ok());
        want.push_back({"Chorus works", v[2]});
        CHECK(same(s, want, "renamed") == 0);
        auto rd = store.read();
        auto events = rd.value()->eventsFor(s.info().id.str());
        std::size_t named = 0, unnamed = 0;
        for (const auto& e : events.value()) {
            named += e.kind == "version.named";
            unnamed += e.kind == "version.unnamed";
        }
        CHECK(named == 5 && unnamed == 1);  // history keeps every naming decision
    }
    // Restart: the names persist and resolve to the recorded content.
    {
        auto svc = WorkspaceService::open(store);
        CHECK(svc.ok());
        auto& s = svc.value();
        CHECK(same(s, want, "after restart") == 0);
        for (const auto& w : want) {
            auto snap = s.snapshotNamed(w.name);
            CHECK(snap.ok() && snap->revision.id == w.revision);
        }
        CHECK(s.verifyGraph(true)->ok());
    }
    return 0;
}

int checkRefusals() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Names");
    auto& s = svc.value();
    const RevisionId v1 = edit(s, "main", 0)->revision;
    // Name rules.
    CHECK(normalizeVersionName("  Mix A ").value() == "Mix A");
    for (const std::string& bad : {std::string(""), std::string("   "), std::string(129, 'x'), std::string("tab\there"),
                                  std::string("line\nbreak"), std::string("del\x7f"), std::string("bad \xc3"), std::string("\xff\xfe"),
                                  std::string("over\xc0\xafong")})
        CHECK(CODE(normalizeVersionName(bad), "ws.version.name"));
    CHECK(normalizeVersionName(std::string(128, 'x')).ok());
    CHECK(CODE(s.nameVersion(v1.str(), "", Actor::user()), "ws.version.name"));
    // Unknown or malformed versions.
    CHECK(CODE(s.nameVersion(processIdGenerator().next<IdKind::Revision>()->str(), "Ghost", Actor::user()), "ws.service.revision"));
    CHECK(!s.nameVersion("rev_not-an-id", "Ghost", Actor::user()).ok());
    // Only the person names or removes.
    CHECK(CODE(s.nameVersion(v1.str(), "By agent", Actor::agent("arranger")), "ws.service.not_permitted"));
    CHECK(CODE(s.nameVersion(v1.str(), "By system", Actor{ActorKind::System, {}}), "ws.service.not_permitted"));
    CHECK(s.nameVersion(v1.str(), "Keep", Actor::user()).ok());
    CHECK(CODE(s.removeVersionName("Keep", Actor::agent("arranger")), "ws.service.not_permitted"));
    // Read-only workspace.
    store.setReadOnly(true);
    CHECK(CODE(s.nameVersion(v1.str(), "Read only", Actor::user()), "ws.service.read_only"));
    CHECK(CODE(s.removeVersionName("Keep", Actor::user()), "ws.service.read_only"));
    store.setReadOnly(false);
    // A failed save stores nothing.
    store.failNextCommitForTest();
    CHECK(!s.nameVersion(v1.str(), "Lost", Actor::user()).ok());
    CHECK(s.namedVersions()->size() == 1 && CODE(s.findVersionName("Lost"), "ws.version.unknown"));
    // Damaged named content is reported, never substituted.
    const std::string scoreHash = s.snapshotAt(v1.str())->revision.scoreHash;
    CHECK(store.corruptBlobForTest(scoreHash, "{\"tampered\":true}"));
    CHECK(!s.snapshotNamed("Keep").ok());
    CHECK(s.findVersionName("Keep").ok());  // the bookmark itself is intact
    return 0;
}

int checkRecordedHashMismatch() {
    // A naming record whose content identity differs from the stored version (damage) is refused on resolve.
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Names");
    auto& s = svc.value();
    const RevisionId v1 = edit(s, "main", 0)->revision;
    {
        auto tx = store.write();
        CHECK(tx.ok());
        mg::Json p = mg::Json::object();
        p["actor"] = mg::Json("user");
        p["name"] = mg::Json("Forged");
        p["revision"] = mg::Json(v1.str());
        p["envelope_hash"] = mg::Json(std::string(64, 'a'));
        EventRecord e{processIdGenerator().next<IdKind::Event>().value(), "version.named", s.info().id.str(), p.dump(), utcNow()};
        CHECK(tx.value()->appendEvent(e).ok() && tx.value()->commit().ok());
    }
    CHECK(CODE(s.snapshotNamed("Forged"), "ws.version.content"));
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_named_versions_core_check) {
    if (checkNamesPersistAndResolve()) return 1;
    if (checkRefusals()) return 1;
    if (checkRecordedHashMismatch()) return 1;
    std::printf("workspace_named_versions_check: OK\n");
    return 0;
}
