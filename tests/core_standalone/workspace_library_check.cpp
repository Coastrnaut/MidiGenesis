// Qt-free workspace library check (MG-334): links only mg_core and runs in every preset including core-only.
// Sightings from memory workspaces (counts across branches, composer-session attention from the checkpoint drafts);
// rebuild by identity (missing entries kept, last-opened carried over, copies ambiguous); recents; forget; JSON and
// file roundtrip with missing/corrupt files; resolution of moved, copied and replaced locations.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/library_index.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/session_record.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
namespace fs = std::filesystem;
using namespace mg::ws;

fs::path g_dir;

mg::Composition score(int pitch) {
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    mg::Note n;
    n.id = c.allocateId();
    n.duration = 480;
    n.pitch = pitch;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}

mg::Status edit(WorkspaceService& s, const std::string& branch, int pitch) {
    auto head = s.snapshot(branch);
    if (!head.ok()) return head.error();
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    r.proposed = envelopeFromScore(score(pitch)).value();
    r.reason = "edit";
    auto c = s.commit(r, Actor::user());
    if (!c.ok()) return c.error();
    return mg::okStatus();
}

WorkspaceSighting sighting(const std::string& path, const WorkspaceId& id, const std::string& title, std::uint64_t seq) {
    WorkspaceSighting s;
    s.path = path;
    s.id = id;
    s.title = title;
    s.headSequence = seq;
    s.versions = static_cast<std::size_t>(seq);
    s.branches = 1;
    s.lastCommit = UtcTime{1000 * static_cast<std::int64_t>(seq)};
    return s;
}

WorkspaceId newId() { return WorkspaceId(processIdGenerator().nextUuid().value()); }

int checkSighting() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Two branches");
    CHECK(svc.ok());
    CHECK(edit(svc.value(), "main", 60).ok());
    CHECK(edit(svc.value(), "main", 61).ok());
    CHECK(svc->createBranch("idea", BranchKind::Draft, "main", Actor::user()).ok());
    CHECK(edit(svc.value(), "idea", 70).ok());
    auto s = sightWorkspace(svc.value(), "C:/songs/two");
    CHECK(s.ok());
    CHECK(s->id == svc->info().id && s->title == "Two branches");
    CHECK(s->branches == 2);
    CHECK(s->versions == 4);  // initial, 2 on main, 1 on idea (shared ancestors counted once)
    CHECK(s->headSequence == 4);
    CHECK(!s->interrupted);

    // A composer session with a running task and a staged proposal needs attention.
    SessionRecord rec;
    rec.origin = "brief";
    rec.status = "running";
    rec.tasks.push_back({"melody", "running"});
    rec.tasks.push_back({"bass", "done"});
    SessionProposalRecord p;
    p.id = "p1";
    p.role = "melody";
    p.status = "staged";
    rec.proposals.push_back(p);
    CHECK(sessionAttention(rec).needed);
    CHECK(saveDraft(svc.value(), "main", kSessionDraftKey, sessionRecordToJson(rec).dump()).ok());
    auto s2 = sightWorkspace(svc.value(), "C:/songs/two");
    CHECK(s2.ok() && s2->interrupted);
    CHECK(s2->interruptedReason.find("1 task") != std::string::npos && s2->interruptedReason.find("1 proposal") != std::string::npos);

    SessionRecord done;
    done.origin = "brief";
    done.status = "finished";
    done.tasks.push_back({"melody", "done"});
    SessionProposalRecord q;
    q.id = "p2";
    q.status = "approved";
    done.proposals.push_back(q);
    CHECK(!sessionAttention(done).needed);
    CHECK(saveDraft(svc.value(), "main", kSessionDraftKey, sessionRecordToJson(done).dump()).ok());
    auto s3 = sightWorkspace(svc.value(), "C:/songs/two");
    CHECK(s3.ok() && !s3->interrupted);
    return 0;
}

int checkRebuildAndRecents() {
    const auto a = newId(), b = newId(), c = newId();
    std::vector<WorkspaceSighting> seen = {sighting("D:/s/a", a, "Alpha", 3), sighting("D:/s/b", b, "Beta", 5),
                                           sighting("D:/t/c", c, "Gamma", 1)};
    LibraryIndex idx = rebuildLibrary(seen, {{"D:/s/broken", "ws.store.corrupt: damaged"}}, std::nullopt, UtcTime{10});
    CHECK(idx.entries.size() == 3 && idx.unreadable.size() == 1);
    CHECK(idx.entries[0].title == "Alpha" && idx.entries[2].title == "Gamma");  // sorted by title
    CHECK(recentEntries(idx, 5).empty());
    recordOpened(idx, seen[1], UtcTime{100});
    recordOpened(idx, seen[0], UtcTime{200});
    auto rec = recentEntries(idx, 5);
    CHECK(rec.size() == 2 && rec[0].id == a && rec[1].id == b);
    CHECK(recentEntries(idx, 1).size() == 1);

    // Rebuild after Beta vanished and Alpha was copied: lastOpened kept; Beta missing (kept); Alpha ambiguous.
    std::vector<WorkspaceSighting> later = {sighting("D:/s/a", a, "Alpha", 4), sighting("E:/copy/a", a, "Alpha", 4),
                                            sighting("D:/t/c", c, "Gamma", 2)};
    LibraryIndex re = rebuildLibrary(later, {}, idx, UtcTime{300});
    CHECK(re.entries.size() == 3);
    const auto* ea = re.find(a);
    const auto* eb = re.find(b);
    CHECK(ea && ea->state == EntryState::Ambiguous && ea->otherPaths.size() == 2 && ea->path.empty());
    CHECK(ea->lastOpened && ea->lastOpened->ms == 200);
    CHECK(eb && eb->state == EntryState::Missing && eb->path == "D:/s/b" && eb->headSequence == 5);
    CHECK(eb->lastOpened && eb->lastOpened->ms == 100);
    CHECK(re.find(c)->headSequence == 2);
    // Back to one location: ok again.
    LibraryIndex once = rebuildLibrary({sighting("E:/copy/a", a, "Alpha", 4)}, {}, re, UtcTime{400});
    CHECK(once.find(a)->state == EntryState::Ok && once.find(a)->path == "E:/copy/a");
    CHECK(once.find(b)->state == EntryState::Missing && once.find(c)->state == EntryState::Missing);
    // Forget removes only the entry.
    CHECK(forgetEntry(once, b) && !once.find(b) && !forgetEntry(once, b));
    return 0;
}

int checkJsonAndFiles() {
    const auto a = newId();
    auto s = sighting("D:/s/a", a, "Alpha", 3);
    s.interrupted = true;
    s.interruptedReason = "previous session ended without closing";
    LibraryIndex idx = rebuildLibrary({s}, {{"D:/x", "ws.store.open: cannot open"}}, std::nullopt, UtcTime{5});
    recordOpened(idx, s, UtcTime{7});
    const mg::Json j = libraryToJson(idx);
    CHECK(j["schema"].asString() == kLibrarySchema);
    // Exactly the documented fields: no song content, no credentials.
    std::set<std::string> keys;
    for (const auto& [k, v] : j["entries"].asArray()[0].asObject()) keys.insert(k);
    const std::set<std::string> expected = {"id", "title", "path", "otherPaths", "state", "headSequence", "versions", "branches",
                                            "lastCommit", "lastOpened", "interrupted", "interruptedReason"};
    CHECK(keys == expected);
    auto back = libraryFromJson(j);
    CHECK(back.ok() && libraryToJson(back.value()).dump() == j.dump());
    mg::Json bad = j;
    bad["schema"] = "other/1";
    CHECK(CODE(libraryFromJson(bad), "ws.library.schema"));

    const fs::path file = g_dir / "songs.library.json";
    CHECK(CODE(loadLibrary(mg::pathToUtf8(file)), "ws.library.missing"));
    CHECK(saveLibrary(mg::pathToUtf8(file), idx).ok());
    auto loaded = loadLibrary(mg::pathToUtf8(file));
    CHECK(loaded.ok() && loaded->entries.size() == 1 && loaded->entries[0].interrupted);
    CHECK(!fs::exists(fs::path(file) += ".bak"));
    {
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out << "{\"schema\":\"mg.workspace.library/1\",\"entries\":[{";
    }
    CHECK(CODE(loadLibrary(mg::pathToUtf8(file)), "ws.library.corrupt"));
    return 0;
}

int checkResolve() {
    const auto a = newId(), other = newId(), lost = newId();
    LibraryIndex idx = rebuildLibrary({sighting("D:/old/a", a, "Alpha", 2), sighting("D:/lost", lost, "Lost", 1)}, {}, std::nullopt,
                                      UtcTime{1});
    std::map<std::string, WorkspaceId> disk = {{"D:/old/a", a}};
    IdAtPath at = [&](const std::string& p) -> std::optional<WorkspaceId> {
        auto it = disk.find(p);
        if (it == disk.end()) return std::nullopt;
        return it->second;
    };
    // Found at the remembered location.
    auto r = resolveWorkspace(idx, a, at, {});
    CHECK(r.kind == ResolveKind::Found && r.path == "D:/old/a" && r.candidates.empty());
    // A copy elsewhere is listed, never chosen, while the remembered location still holds the song.
    r = resolveWorkspace(idx, a, at, {sighting("D:/old/a", a, "Alpha", 2), sighting("Z:/copy/a", a, "Alpha", 2)});
    CHECK(r.kind == ResolveKind::Found && r.path == "D:/old/a" && r.candidates.size() == 1 && r.candidates[0] == "Z:/copy/a");
    // Moved: old location empty, one new location.
    disk.clear();
    disk["E:/new/a"] = a;
    r = resolveWorkspace(idx, a, at, {sighting("E:/new/a", a, "Alpha", 2)});
    CHECK(r.kind == ResolveKind::Moved && r.path == "E:/new/a");
    CHECK(idx.find(a)->path == "E:/new/a" && idx.find(a)->state == EntryState::Ok);
    // Replaced: the remembered location now holds another song; the one copy elsewhere is used, never the other song.
    disk.clear();
    disk["E:/new/a"] = other;
    disk["F:/moved/a"] = a;
    r = resolveWorkspace(idx, a, at, {sighting("E:/new/a", other, "Other", 9), sighting("F:/moved/a", a, "Alpha", 2)});
    CHECK(r.kind == ResolveKind::Moved && r.path == "F:/moved/a" && r.oldPathRejected);
    // Copies: two locations, no choice, library location unchanged.
    disk.clear();
    r = resolveWorkspace(idx, a, at, {sighting("G:/one", a, "Alpha", 2), sighting("H:/two", a, "Alpha", 2)});
    CHECK(r.kind == ResolveKind::Ambiguous && r.path.empty() && r.candidates.size() == 2);
    CHECK(idx.find(a)->path == "F:/moved/a");
    // Replaced with no other copy: missing, and the other song is not returned.
    disk["F:/moved/a"] = other;
    r = resolveWorkspace(idx, a, at, {sighting("F:/moved/a", other, "Other", 9)});
    CHECK(r.kind == ResolveKind::Missing && r.path.empty() && r.oldPathRejected);
    // Unknown identity.
    r = resolveWorkspace(idx, newId(), at, {});
    CHECK(r.kind == ResolveKind::Unknown);
    for (auto k : {ResolveKind::Found, ResolveKind::Moved, ResolveKind::Ambiguous, ResolveKind::Missing, ResolveKind::Unknown})
        CHECK(!resolveKindName(k).empty());
    return 0;
}
}  // namespace

MG_TEST_MAIN(workspace_library_core_check) {
    g_dir = fs::temp_directory_path() / ("mg_library_" + std::to_string(std::random_device{}()));
    const mgtest::TempGuard tempGuard(g_dir);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    fs::create_directories(g_dir);
    int rc = 0;
    for (auto f : {checkSighting, checkRebuildAndRecents, checkJsonAndFiles, checkResolve})
        if (f() != 0) rc = 1;
    std::error_code ec;
    fs::remove_all(g_dir, ec);
    if (rc == 0) std::printf("workspace_library_check: OK\n");
    return rc;
}
