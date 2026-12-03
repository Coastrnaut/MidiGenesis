// Qt-free branch creation check (MG-381): links only mg_core and runs in every preset including core-only.
// Alternatives are created from an older version, a named version and another branch's head. Before and after each
// creation the test compares every existing branch head token, every branch history, the undo state, the named versions
// and the stored content items (count, bytes and identities): nothing changes and no content is stored; the alternative
// starts with exactly the source content and empty undo stacks, and editing it never touches the source. Invalid names
// (including case variants), main, unknown or damaged sources, forged names and read-only workspaces are refused.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Branches";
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

// Everything that must stay unchanged by branch creation.
struct World {
    std::map<std::string, std::string> heads;                 // branch name -> head token
    std::map<std::string, std::vector<std::string>> history;  // branch name -> revision ids, newest first
    std::map<std::string, std::string> undo;                  // branch name -> undo target id
    std::vector<std::string> names;
    BlobStats blobs;
};

World capture(WorkspaceService& s, MemoryWorkspaceStore& store) {
    World w;
    for (const auto& b : s.branches().value()) {
        w.heads[b.name] = s.snapshot(b.name)->token.str();
        for (const auto& h : s.history(b.name, 1000).value()) w.history[b.name].push_back(h.record.id.str());
        auto st = s.undoState(b.name).value();
        w.undo[b.name] = st.undoTarget ? st.undoTarget->str() : "";
    }
    for (const auto& n : s.namedVersions().value()) w.names.push_back(n.name + "=" + n.revision.str());
    w.blobs = store.read().value()->blobs().stats();
    return w;
}

int unchanged(const World& before, const World& after, const char* where) {
    for (const auto& [name, token] : before.heads)
        if (!after.heads.count(name) || after.heads.at(name) != token || after.history.at(name) != before.history.at(name) ||
            after.undo.at(name) != before.undo.at(name)) {
            std::fprintf(stderr, "%s: branch '%s' changed\n", where, name.c_str());
            return 1;
        }
    if (after.names != before.names || after.blobs.blobs != before.blobs.blobs || after.blobs.bytes != before.blobs.bytes) {
        std::fprintf(stderr, "%s: names or stored content changed (%zu -> %zu items)\n", where, before.blobs.blobs, after.blobs.blobs);
        return 1;
    }
    return 0;
}

int checkCreateFromAnySource() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Branches");
    CHECK(svc.ok());
    auto& s = svc.value();
    std::vector<RevisionId> v{s.snapshot("main")->revision.id};
    for (int i = 0; i < 3; ++i) v.push_back(edit(s, "main", i)->revision);  // v[1..3]
    CHECK(s.nameVersion(v[2].str(), "Bridge idea", Actor::user()).ok());
    CHECK(s.createBranch("draft", BranchKind::Draft, "main", Actor::user()).ok());
    const RevisionId draftHead = edit(s, "draft", 7)->revision;
    struct Case {
        std::string name;
        RevisionId expected;
        int kind;  // 0 revision id, 1 named version, 2 branch head
        std::string from;
    };
    const std::vector<Case> cases = {{"Older take", v[1], 0, v[1].str()},
                                     {"From the empty start", v[0], 0, v[0].str()},
                                     {"Bridge alternative", v[2], 1, "bridge IDEA"},
                                     {"Draft copy", draftHead, 2, "draft"}};
    for (const auto& c : cases) {
        const World before = capture(s, store);
        auto b = c.kind == 1 ? s.createBranchFromVersion(c.name, BranchKind::Alternative, c.from, Actor::user())
                             : s.createBranch(c.name, BranchKind::Alternative, c.from, Actor::user());
        if (!b.ok()) std::fprintf(stderr, "%s: %s\n", c.name.c_str(), b.error().message.c_str());
        CHECK(b.ok() && b->head == c.expected && b->forkedFrom == c.expected && b->kind == BranchKind::Alternative);
        const World after = capture(s, store);
        CHECK(unchanged(before, after, c.name.c_str()) == 0);  // original heads unchanged, no content stored
        auto snap = s.snapshot(c.name);
        CHECK(snap.ok() && snap->revision.id == c.expected);
        CHECK(snap->revision.envelopeHash == s.snapshotAt(c.expected.str())->revision.envelopeHash);
        auto st = s.undoState(c.name);
        CHECK(st.ok() && !st->canUndo() && !st->canRedo());
        // The creation record names the source and its content identity.
        auto rd = store.read();
        auto events = rd.value()->eventsFor(b->id.str());
        CHECK(events.ok() && events->size() == 1 && events->front().kind == "branch.created");
        auto p = mg::Json::parse(events->front().payload).value();
        CHECK(p["from"].asString() == c.expected.str() && p["envelope_hash"].asString() == snap->revision.envelopeHash);
        if (c.kind == 1) CHECK(p["source"]["version_name"].asString() == "Bridge idea");
        if (c.kind == 2) CHECK(p["source"]["branch"].isString() && p["source"]["token"].asString() == before.heads.at("draft"));
    }
    // Editing an alternative never touches its source branch; only then is new content stored.
    const World before = capture(s, store);
    CHECK(edit(s, "Older take", 30).ok());
    const World after = capture(s, store);
    CHECK(after.heads.at("main") == before.heads.at("main") && after.heads.at("draft") == before.heads.at("draft"));
    CHECK(after.blobs.blobs > before.blobs.blobs);
    CHECK(store.read().value()->blobs().verifyAll().empty());  // shared content still verifies
    auto rep = s.verifyGraph(true);
    CHECK(rep.ok() && rep->ok() && rep->branches == 6);
    // Alternatives of alternatives.
    CHECK(s.createBranch("Second level", BranchKind::Alternative, "Older take", Actor::user()).ok());
    CHECK(s.verifyGraph(true)->ok());
    return 0;
}

int checkRefusals() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Branches");
    auto& s = svc.value();
    const RevisionId v1 = edit(s, "main", 0)->revision;
    const RevisionId v2 = edit(s, "main", 1)->revision;
    CHECK(s.createBranch("Idea", BranchKind::Alternative, v1.str(), Actor::user()).ok());
    const World before = capture(s, store);
    const std::size_t count = s.branches()->size();
    CHECK(CODE(s.createBranch("IDEA", BranchKind::Alternative, v2.str(), Actor::user()), "ws.service.name"));  // case variant
    CHECK(CODE(s.createBranch("main", BranchKind::Draft, v2.str(), Actor::user()), "ws.service.name"));
    CHECK(CODE(s.createBranch("", BranchKind::Draft, v2.str(), Actor::user()), "ws.service.name"));
    CHECK(CODE(s.createBranch(std::string(129, 'b'), BranchKind::Draft, v2.str(), Actor::user()), "ws.service.name"));
    CHECK(CODE(s.createBranch("bad\nname", BranchKind::Draft, v2.str(), Actor::user()), "ws.service.name"));
    CHECK(CODE(s.createBranch("Second main", BranchKind::Main, v2.str(), Actor::user()), "ws.service.kind"));
    CHECK(CODE(s.createBranch("Ghost", BranchKind::Draft, processIdGenerator().next<IdKind::Revision>()->str(), Actor::user()),
               "ws.service.revision"));
    CHECK(CODE(s.createBranch("Ghost", BranchKind::Draft, "no-such-branch", Actor::user()), "ws.service.branch"));
    CHECK(CODE(s.createBranchFromVersion("Ghost", BranchKind::Draft, "No such name", Actor::user()), "ws.version.unknown"));
    store.setReadOnly(true);
    CHECK(CODE(s.createBranch("Read only", BranchKind::Draft, v2.str(), Actor::user()), "ws.service.read_only"));
    store.setReadOnly(false);
    store.failNextCommitForTest();
    CHECK(!s.createBranch("Lost", BranchKind::Draft, v2.str(), Actor::user()).ok());
    CHECK(s.branches()->size() == count);
    CHECK(unchanged(before, capture(s, store), "refusals") == 0);
    // A forged naming record whose content identity differs is refused.
    {
        auto tx = store.write();
        mg::Json p = mg::Json::object();
        p["actor"] = mg::Json("user");
        p["name"] = mg::Json("Forged");
        p["revision"] = mg::Json(v2.str());
        p["envelope_hash"] = mg::Json(std::string(64, 'a'));
        EventRecord e{processIdGenerator().next<IdKind::Event>().value(), "version.named", s.info().id.str(), p.dump(), utcNow()};
        CHECK(tx.value()->appendEvent(e).ok() && tx.value()->commit().ok());
    }
    CHECK(CODE(s.createBranchFromVersion("From forged", BranchKind::Draft, "Forged", Actor::user()), "ws.version.content"));
    // Damaged source content: never branch from content that cannot be verified.
    CHECK(store.corruptBlobForTest(s.snapshotAt(v2.str())->revision.scoreHash, "{\"tampered\":true}"));
    auto damaged = s.createBranch("From damage", BranchKind::Draft, v2.str(), Actor::user());
    CHECK(!damaged.ok() && damaged.error().code.rfind("ws.blob.", 0) == 0);
    CHECK(s.branches()->size() == count);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_branch_creation_core_check) {
    if (checkCreateFromAnySource()) return 1;
    if (checkRefusals()) return 1;
    std::printf("workspace_branch_creation_check: OK\n");
    return 0;
}
