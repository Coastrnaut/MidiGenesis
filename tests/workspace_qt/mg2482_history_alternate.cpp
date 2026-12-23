// MG-2482 (extends MG-391): the history keeps a rejected musical alternate available, and shows the same history after
// a refresh. Real SQLite song files in a temporary folder; offline, no provider.
// ac01: an assistant alternate rejected by the person (MG-509 reject and retain) still loads with its original content
//       hash, is listed as rejected with the reason and compares with main the same way after a reopen, after later
//       edits, undo and redo, after a second reopen, and in a song exported and imported elsewhere (where it can be
//       reinstated). Reject / reinstate / reject keeps every record and the latest mark. A cleanup without a preview's
//       code or with a wrong code removes nothing; the confirmed previewed cleanup removes only the alternate.
// ac02: after a reopen the history description (manifest text), branch heads, names, two comparisons and three history
//       searches are identical; after a new edit an index brought up to date equals a fresh one and every view shows
//       the new version at once; a stale approval and an edit of the locked note are refused and change no view.
// Contract: specs/2482-mg-2482-extends-mg-391-history-integration/contracts/history-views.md.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QTemporaryDir>

#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/history_manifest.h"
#include "midigenesis/workspace/history_search.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/revision_restore.h"
#include "midigenesis/workspace/storage_budget.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace/version_diff.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_OK(r) do { if (!(r).ok()) { std::fprintf(stderr, "CHECK failed: %s.ok(): %s %s (%s:%d)\n", #r, (r).error().code.c_str(), (r).error().message.c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace {

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

mg::Composition song() {
    mg::Composition c;
    c.title = "History";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 60 + i;
        n.locked = i == 0;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

mg::Result<CommitResult> commit(WorkspaceService& s, const std::string& branch, const std::string& token,
                                const std::function<void(mg::Composition&)>& f, ChangeKind kind = ChangeKind::ManualEdit) {
    auto snap = s.snapshot(branch);
    if (!snap.ok()) return snap.error();
    mg::Composition c = snap->envelope.score;
    f(c);
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = token;
    auto env = envelopeFromScore(c, snap->envelope.constraints);
    if (!env.ok()) return env.error();
    r.proposed = std::move(env).take();
    r.kind = kind;
    r.reason = "history";
    return s.commit(r, Actor::user());
}
std::string head(WorkspaceService& s, const std::string& branch = "main") { return s.snapshot(branch)->token.str(); }

// One open song: store plus service, reopened on demand.
struct Song {
    std::string db;
    std::unique_ptr<SqliteWorkspaceStore> store;
    std::optional<WorkspaceService> svc;
    bool open() {
        svc.reset();
        store.reset();
        auto st = SqliteWorkspaceStore::open(db);
        if (!st.ok()) return false;
        store = std::move(st).take();
        auto s = WorkspaceService::open(*store);
        if (!s.ok()) return false;
        svc.emplace(std::move(s).take());
        return true;
    }
};

// What the person can see of the rejected alternate.
struct AlternateProbe {
    bool loads = false;
    std::string hash, diff, rationale;
    bool rejected = false;
    std::size_t records = 0;
    bool operator==(const AlternateProbe&) const = default;
};

std::string diffText(const VersionDiff& d) {
    std::string t = d.fromHash + ">" + d.toHash + "|" + d.summary();
    for (const auto& n : d.notes) t += "|" + std::string(diffKindName(n.kind));
    return t;
}

AlternateProbe probe(WorkspaceService& svc, const SavedCandidate& alt, const std::string& against) {
    AlternateProbe p;
    auto snap = svc.snapshotAt(alt.revision.str());
    if (snap.ok()) {
        p.loads = true;
        p.hash = snap->token.contentHash;
    }
    auto d = diffVersions(svc, against, alt.revision.str());
    if (d.ok()) p.diff = diffText(d.value());
    auto disp = mg::orch::candidateDisposition(svc, alt.revision);
    if (disp.ok()) {
        p.rejected = disp->rejected;
        p.records = disp->history.size();
        if (!disp->history.empty()) p.rationale = disp->history.back().rationale;
    }
    return p;
}

// Every history view the contract names.
struct HistoryView {
    std::string manifest;
    std::map<std::string, std::string> heads;
    std::vector<std::string> names, diffs;
    std::map<std::string, std::vector<std::uint64_t>> searches;
    std::vector<std::string> rejected;
    bool operator==(const HistoryView&) const = default;
};

std::vector<std::uint64_t> sequences(const HistoryIndex& idx, const HistoryQuery& q) {
    std::vector<std::uint64_t> out;
    auto page = idx.query(q);
    if (!page.ok()) return {0};
    for (const auto& e : page->entries) out.push_back(e.sequence);
    return out;
}

std::map<std::string, std::vector<std::uint64_t>> searches(const HistoryIndex& idx, const std::string& trackId) {
    std::map<std::string, std::vector<std::uint64_t>> s;
    HistoryQuery main;
    main.branch = "main";
    s["branch=main"] = sequences(idx, main);
    HistoryQuery inst;
    inst.instrument = "trk:" + trackId;
    s["instrument"] = sequences(idx, inst);
    HistoryQuery user;
    user.authorType = ActorKind::User;
    s["author=user"] = sequences(idx, user);
    HistoryQuery agent;
    agent.authorType = ActorKind::Agent;
    s["author=agent"] = sequences(idx, agent);
    return s;
}

HistoryView view(Song& song, const std::vector<std::pair<std::string, std::string>>& pairs, const std::string& trackId) {
    HistoryView v;
    {
        auto rd = song.store->read();
        if (rd.ok()) {
            auto m = buildHistoryManifest(*rd.value());
            if (m.ok()) v.manifest = historyManifestToJson(m.value()).dump();
        }
    }
    auto& svc = *song.svc;
    for (const auto& b : svc.branches().value()) v.heads[b.name] = head(svc, b.name);
    for (const auto& n : svc.namedVersions().value()) v.names.push_back(n.name + "=" + n.revision.str());
    for (const auto& [a, b] : pairs) {
        auto d = diffVersions(svc, a, b);
        v.diffs.push_back(d.ok() ? diffText(d.value()) : "error:" + d.error().code);
    }
    auto idx = HistoryIndex::build(svc);
    if (idx.ok()) v.searches = searches(idx.value(), trackId);
    auto rej = mg::orch::rejectedCandidates(svc);
    if (rej.ok())
        for (const auto& r : rej.value()) v.rejected.push_back(r.candidate.str());
    return v;
}

mg::Result<SavedCandidate> makeAlternate(WorkspaceService& svc, int note, int by) {
    auto b = svc.snapshot("main");
    if (!b.ok()) return b.error();
    mg::Composition c = b->envelope.score;
    c.tracks[0].notes[static_cast<std::size_t>(note)].pitch += by;
    auto env = envelopeFromScore(c);
    if (!env.ok()) return env.error();
    return saveCandidate(svc, b.value(), "candidate/history", env.value(), "melody", "idea");
}

// A song with a locked note, edits, an alternative branch merged keeping current, a restore and names.
mg::Result<RevisionId> build(Song& s) {
    auto created = WorkspaceService::create(*s.store, "History song");
    if (!created.ok()) return created.error();
    s.svc.emplace(std::move(created).take());
    auto& svc = *s.svc;
    if (auto c = commit(svc, "main", head(svc), [](mg::Composition& c) { c = song(); }, ChangeKind::LockChange); !c.ok()) return c.error();
    auto v2 = commit(svc, "main", head(svc), [](mg::Composition& c) { c.tracks[0].notes[1].pitch += 1; });
    if (!v2.ok()) return v2.error();
    if (auto b = svc.createBranch("Alt", BranchKind::Alternative, v2->revision.str(), Actor::user()); !b.ok()) return b.error();
    if (auto c = commit(svc, "Alt", head(svc, "Alt"), [](mg::Composition& c) { c.tracks[0].notes[2].pitch += 4; }); !c.ok()) return c.error();
    if (auto c = commit(svc, "main", head(svc), [](mg::Composition& c) { c.tracks[0].notes[2].pitch += 1; }); !c.ok()) return c.error();
    {
        auto staged = stageMerge(svc, "main", "Alt", MergeScope{});
        if (!staged.ok()) return staged.error();
        std::vector<ConflictResolution> keep;
        for (const auto& row : conflictRows(staged.value())) keep.push_back({row.key, ConflictChoice::KeepCurrent, std::nullopt});
        auto resolved = resolveConflicts(staged.value(), keep);
        if (!resolved.ok()) return resolved.error();
        auto person = DocumentBridge::attach(svc, "main");
        if (!person.ok()) return person.error();
        if (auto m = commitMerge(person.value(), resolved.value(), "merge alt"); !m.ok()) return m.error();
        if (auto r = restoreVersion(person.value(), v2->revision.str(), "back to v2"); !r.ok()) return r.error();
    }
    if (auto n = svc.nameVersion(v2->revision.str(), "Second", Actor::user()); !n.ok()) return n.error();
    return v2->revision;
}

int caseAc01(const QString& root) {
    QDir(root).mkpath("song");
    Song s{u8(root + "/song/song.db")};
    {
        auto st = SqliteWorkspaceStore::open(s.db);
        CHECK_OK(st);
        s.store = std::move(st).take();
    }
    auto v2 = build(s);
    CHECK_OK(v2);
    auto alt = makeAlternate(*s.svc, 4, 5);
    CHECK_OK(alt);
    const std::string mainAtSave = head(*s.svc);
    auto rej = mg::orch::rejectCandidate(*s.svc, processIdGenerator(), {alt->revision.str(), alt->hash}, "too busy", Actor::user(), utcNow());
    CHECK_OK(rej);
    const AlternateProbe first = probe(*s.svc, alt.value(), "main");
    CHECK(first.loads && first.hash == alt->hash && first.rejected && first.rationale == "too busy" && first.records == 1);
    CHECK(!first.diff.empty());

    // Reopen: unchanged.
    CHECK(s.open());
    CHECK(probe(*s.svc, alt.value(), "main") == first);
    // Later edits on main, undo and redo, reopen: the alternate is still there, unchanged against the head it was saved on.
    const AlternateProbe pinned = probe(*s.svc, alt.value(), mainAtSave);
    CHECK_OK(commit(*s.svc, "main", head(*s.svc), [](mg::Composition& c) { c.tracks[0].notes[6].pitch += 2; }));
    CHECK_OK(commit(*s.svc, "main", head(*s.svc), [](mg::Composition& c) { c.tracks[0].notes[7].pitch -= 1; }));
    {
        auto person = DocumentBridge::attach(*s.svc, "main");
        CHECK_OK(person);
        CHECK_OK(person->undo());
        CHECK_OK(person->redo());
    }
    CHECK(s.open());
    CHECK(probe(*s.svc, alt.value(), mainAtSave) == pinned);
    {
        const auto now = probe(*s.svc, alt.value(), "main");
        CHECK(now.loads && now.hash == alt->hash && now.rejected && now.rationale == "too busy");
    }
    // Reject, reinstate, reject: every record kept, the latest mark wins.
    CHECK_OK(mg::orch::reinstateCandidate(*s.svc, processIdGenerator(), alt->revision, "second look", Actor::user(), utcNow()));
    CHECK(!probe(*s.svc, alt.value(), mainAtSave).rejected);
    CHECK_OK(mg::orch::rejectCandidate(*s.svc, processIdGenerator(), {alt->revision.str(), alt->hash}, "still too busy", Actor::user(), utcNow()));
    CHECK(s.open());
    const AlternateProbe before = probe(*s.svc, alt.value(), mainAtSave);
    CHECK(before.loads && before.hash == alt->hash && before.rejected && before.records == 3 && before.rationale == "still too busy");

    // Export and import elsewhere.
    ArchiveRequest req;
    req.target = u8(root + "/song.mgarchive");
    CHECK_OK(exportArchive(*s.store, req, sqliteStoreOpener()));
    QDir(root).mkpath("in");
    CHECK_OK(importArchiveAsNewWorkspace(req.target, u8(root + "/in/copy"), "song.db", sqliteStoreOpener()));
    {
        Song copy{u8(root + "/in/copy/song.db")};
        CHECK(copy.open());
        CHECK(probe(*copy.svc, alt.value(), mainAtSave) == before);
        auto listed = mg::orch::rejectedCandidates(*copy.svc);
        CHECK_OK(listed);
        CHECK(listed->size() == 1 && listed->front().candidate == alt->revision);
        CHECK_OK(mg::orch::reinstateCandidate(*copy.svc, processIdGenerator(), alt->revision, "taken back", Actor::user(), utcNow()));
        CHECK(!probe(*copy.svc, alt.value(), mainAtSave).rejected);
    }
    CHECK(probe(*s.svc, alt.value(), mainAtSave) == before);  // the source is untouched by the copy

    // Cleanup: only the confirmed previewed plan removes it.
    std::string code;
    {
        auto rd = s.store->read();
        CHECK_OK(rd);
        auto plan = previewCleanup(*rd.value(), {alt->revision});
        CHECK_OK(plan);
        code = plan->code;
    }
    std::string manifestBefore;
    std::vector<std::string> otherRevisions;
    {
        auto rd = s.store->read();
        auto m = buildHistoryManifest(*rd.value());
        CHECK_OK(m);
        manifestBefore = historyManifestToJson(m.value()).dump();
        for (const auto& r : m->revisions)
            if (r.id != alt->revision.str()) otherRevisions.push_back(r.id);
    }
    for (const std::string& wrong : {std::string(), std::string(64, '0')}) {
        auto bad = s.svc->cleanupCandidates({alt->revision}, wrong, Actor::user());
        CHECK(!bad.ok());
        auto rd = s.store->read();
        CHECK(historyManifestToJson(buildHistoryManifest(*rd.value()).value()).dump() == manifestBefore);
    }
    CHECK(s.open());
    CHECK(probe(*s.svc, alt.value(), mainAtSave) == before);
    CHECK_OK(s.svc->cleanupCandidates({alt->revision}, code, Actor::user()));
    CHECK(s.open());
    CHECK(!s.svc->snapshotAt(alt->revision.str()).ok());
    for (const auto& id : otherRevisions) {
        auto r = RevisionId::parse(id);
        CHECK_OK(r);
        CHECK(s.svc->snapshotAt(id).ok());
    }
    {
        auto rd = s.store->read();
        auto evs = rd.value()->events(100000);
        CHECK_OK(evs);
        bool recorded = false;
        for (const auto& e : evs.value()) recorded = recorded || e.kind == kHistoryCleanupEvent;
        CHECK(recorded);
    }
    CHECK(s.svc->verifyGraph(true).value().ok());
    std::printf("mg2482_history_alternate ac01: OK rejected alternate kept its content hash, rejected mark and comparison "
                "through 4 reopens, 2 edits, undo/redo, reject/reinstate/reject (%zu records) and export+import (reinstated "
                "there); wrong or missing cleanup codes removed nothing; the confirmed previewed cleanup removed only it "
                "(%zu other versions load)\n",
                before.records, otherRevisions.size());
    return 0;
}

int caseAc02(const QString& root) {
    QDir(root).mkpath("song");
    Song s{u8(root + "/song/song.db")};
    {
        auto st = SqliteWorkspaceStore::open(s.db);
        CHECK_OK(st);
        s.store = std::move(st).take();
    }
    auto v2 = build(s);
    CHECK_OK(v2);
    auto alt = makeAlternate(*s.svc, 5, 3);
    CHECK_OK(alt);
    CHECK_OK(mg::orch::rejectCandidate(*s.svc, processIdGenerator(), {alt->revision.str(), alt->hash}, "no", Actor::user(), utcNow()));
    const std::string trackId = std::to_string(s.svc->snapshot("main")->envelope.score.tracks[0].id);
    const std::vector<std::pair<std::string, std::string>> pairs = {{v2->str(), "main"}, {"Second", alt->revision.str()}};

    const HistoryView before = view(s, pairs, trackId);
    CHECK(!before.manifest.empty() && before.heads.size() >= 3 && before.names.size() == 1 && before.rejected.size() == 1);
    for (const auto& [label, seqs] : before.searches) CHECK(!(seqs.size() == 1 && seqs[0] == 0));
    CHECK(!before.searches.at("branch=main").empty() && !before.searches.at("author=agent").empty());
    CHECK(s.open());
    CHECK(view(s, pairs, trackId) == before);

    // An index kept open across a change and brought up to date equals a fresh one; the new version shows at once.
    auto kept = HistoryIndex::build(*s.svc);
    CHECK_OK(kept);
    const std::uint64_t lastBefore = kept->lastSequence();
    const std::string headBefore = head(*s.svc);
    const std::string headRevBefore = s.svc->snapshot("main")->revision.id.str();
    auto edit = commit(*s.svc, "main", head(*s.svc), [](mg::Composition& c) { c.tracks[0].notes[3].pitch += 2; });
    CHECK_OK(edit);
    CHECK_OK(kept->extend(*s.svc));
    auto fresh = HistoryIndex::build(*s.svc);
    CHECK_OK(fresh);
    CHECK(kept->entries() == fresh->entries());
    auto branchText = [](const HistoryIndex& i) {
        std::string t;
        for (const auto& b : i.branches()) t += b.id.str() + ":" + b.name + ":" + (b.head ? b.head->str() : "") + ";";
        return t;
    };
    CHECK(branchText(kept.value()) == branchText(fresh.value()));
    CHECK(kept->lastSequence() > lastBefore);
    CHECK(searches(kept.value(), trackId) == searches(fresh.value(), trackId));
    const HistoryView after = view(s, pairs, trackId);
    CHECK(after.manifest != before.manifest && after.manifest.find(edit->revision.str()) != std::string::npos);
    CHECK(after.searches.at("branch=main").front() == kept->lastSequence());
    {
        auto d = diffVersions(*s.svc, headRevBefore, "main");
        CHECK_OK(d);
        CHECK(d->count(DiffKind::Modified) == 1);
    }
    CHECK(s.open());
    CHECK(view(s, pairs, trackId) == after);

    // Refused changes after the reopen leave every view unchanged.
    const std::string stale = headBefore;
    auto late = commit(*s.svc, "main", stale, [](mg::Composition& c) { c.tracks[0].notes[1].pitch += 9; });
    CHECK(!late.ok() && late.error().code == "ws.service.stale");
    CHECK(view(s, pairs, trackId) == after);
    auto locked = commit(*s.svc, "main", head(*s.svc), [](mg::Composition& c) { c.tracks[0].notes[0].pitch += 1; });
    CHECK(!locked.ok() && locked.error().code == "ws.service.locked");
    CHECK(view(s, pairs, trackId) == after);
    CHECK(s.open());
    CHECK(view(s, pairs, trackId) == after);
    std::printf("mg2482_history_alternate ac02: OK history description, %zu branch heads, names, %zu comparisons and %zu "
                "searches identical after reopen; extended index equals a rebuilt one and shows the new version at once; "
                "stale and locked changes refused with no view changed\n",
                after.heads.size(), after.diffs.size(), after.searches.size());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2482_history_alternate, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg2482_history_alternate ac01|ac02\n");
        return 2;
    }
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    const std::string c = argv[1];
    if (c == "ac01") return caseAc01(dir.path());
    if (c == "ac02") return caseAc02(dir.path());
    std::fprintf(stderr, "unknown case %s\n", c.c_str());
    return 2;
}
