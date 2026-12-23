// MG-2968 (additions to MG-382): a view switch changes the active branch without making a new version, on real
// workspace files across closing and reopening, and the history tools land on the right branch around switches.
// Session 1: main (song + edit), alternative "Darker" forked from main (two edits, one undone); close.
// Session 2: reopen; both branches' undo/redo state equals the state before closing; four switches, a switch to the
// branch already shown and a refused unknown switch write nothing; one undo on Darker changes only Darker; a planted
// "switch" that writes a version is caught by the same record counter (separate file); the same note changed on both branches gives a
// staged merge Darker -> main whose conflict table is identical before and after switching away and back, and staging
// writes nothing; restoring the fork version on Darker appends exactly one version with that content to Darker only.
// Session 3: reopen; history search on Darker finds the restore; an assistant candidate is staged for main (nothing
// written) and promoted as a named alternative (one branch, head = candidate, no other head moves), where an undo is
// refused with nothing written; the cleanup preview writes nothing and names no version of a person's branch; switches
// still write nothing. Contract: specs/2968-mg-2968-additions-mg-382-eng/contracts/switch-journey.md.
// Prints "mg2968_switch_journey: OK ..." (last line). Offline; test-time only.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include <algorithm>
#include <cstdio>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/history_search.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/revision_restore.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/storage_budget.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

const char* kAlt = "Darker";

mg::Composition song() {
    mg::Composition c;
    c.title = "Switch journey";
    for (int t = 0; t < 2; ++t) {
        mg::Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "Lead" : "Bass";
        for (int i = 0; i < 8; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 480;
            n.pitch = static_cast<std::uint8_t>((t == 0 ? 64 : 40) + i);
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    return c;
}

mg::Composition nudged(const mg::Composition& c, int track, int note, int pitch) {
    mg::Composition e = c;
    e.tracks[static_cast<std::size_t>(track)].notes[static_cast<std::size_t>(note)].pitch = static_cast<std::uint8_t>(pitch);
    return e;
}

struct Open {
    std::unique_ptr<SqliteWorkspaceStore> store;
    std::optional<WorkspaceService> service;
};

mg::Result<Open> openFile(const std::string& path, bool create) {
    auto st = SqliteWorkspaceStore::open(path);
    if (!st.ok()) return st.error();
    Open o;
    o.store = std::move(st).take();
    auto svc = create ? WorkspaceService::create(*o.store, "Switch journey") : WorkspaceService::open(*o.store);
    if (!svc.ok()) return svc.error();
    o.service.emplace(std::move(svc).take());
    return o;
}

// Every record kind a switch must not write, read in one read transaction: the snapshot summary (identity, schema,
// branches with heads, every version, blob digest, event/candidate/proposal/decision/session/task counts, the version
// history with names) and the latest checkpoint of every branch.
struct Counts {
    SnapshotSummary summary;
    std::vector<std::string> checkpoints;
    bool operator==(const Counts&) const = default;
};

mg::Result<Counts> counts(Open& o) {
    auto rd = o.store->read();
    if (!rd.ok()) return rd.error();
    Counts c;
    auto sum = summarizeSnapshot(*rd.value());
    if (!sum.ok()) return sum.error();
    c.summary = std::move(sum).take();
    auto branches = rd.value()->branches();
    if (!branches.ok()) return branches.error();
    for (const auto& b : branches.value()) {
        auto cp = rd.value()->latestCheckpoint(b.id);
        if (!cp.ok()) return cp.error();
        c.checkpoints.push_back(b.name + "=" + (cp.value() ? cp.value()->id.str() : std::string("-")));
    }
    return c;
}

// The view switch (MG-382): resolve the target, read its pending work, attach the document to it. Writes nothing.
mg::Result<DocumentBridge> switchTo(WorkspaceService& svc, const std::string& branch) {
    auto target = resolveSwitchTarget(svc, branch);
    if (!target.ok()) return target.error();
    auto pending = pendingWork(svc, branch);
    if (!pending.ok()) return pending.error();
    return DocumentBridge::attach(svc, branch);
}

// Planted: a "switch" that writes the view into the song as a new version (MG-382 reverted).
mg::Status plantedWritingSwitch(WorkspaceService& svc, const std::string& branch) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return head.error();
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    mg::Composition score = head->envelope.score;
    score.title += " (" + branch + " view)";
    auto env = envelopeFromScore(std::move(score));
    if (!env.ok()) return env.error();
    r.proposed = std::move(env).take();
    r.reason = "switch view";
    auto c = svc.commit(r, Actor::user());
    if (!c.ok()) return c.error();
    return mg::okStatus();
}

bool sameUndo(const UndoState& a, const UndoState& b) {
    return a.undoTarget == b.undoTarget && a.redoTarget == b.redoTarget && a.undoDepth == b.undoDepth && a.redoDepth == b.redoDepth;
}

bool sameRows(const std::vector<ConflictRow>& a, const std::vector<ConflictRow>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].key != b[i].key || a[i].title != b[i].title || a[i].reason != b[i].reason || a[i].baseText != b[i].baseText ||
            a[i].currentText != b[i].currentText || a[i].incomingText != b[i].incomingText || a[i].options != b[i].options)
            return false;
    return true;
}

// Every version a branch contains (its head and all ancestors).
std::set<std::string> contained(WorkspaceService& svc, const std::string& branch) {
    std::set<std::string> out;
    auto h = svc.history(branch, 1000);
    if (h.ok())
        for (const auto& s : h.value()) out.insert(s.record.id.str());
    return out;
}

int switches = 0;

int journey(const QString& root) {
    const std::string path = QDir(root).filePath(QStringLiteral("song/workspace.sqlite")).toUtf8().toStdString();
    QDir(root).mkpath(QStringLiteral("song"));
    std::string forkRevision;
    UndoState mainUndo1, altUndo1;
    std::string mainHead1, altHead1;
    // ---------------- session 1 ----------------
    {
        auto o = openFile(path, true);
        CHECK(o.ok());
        auto& svc = *o->service;
        auto main = DocumentBridge::attach(svc).take();
        CHECK(main.edit(song(), "seed").ok());
        CHECK(main.edit(nudged(main.score(), 0, 1, 70), "main edit").ok());
        forkRevision = svc.snapshot("main").value().revision.id.str();
        CHECK(svc.createBranch(kAlt, BranchKind::Alternative, "main", Actor::user()).ok());
        auto alt = switchTo(svc, kAlt);
        CHECK(alt.ok());
        CHECK(alt->edit(nudged(alt->score(), 1, 2, 30), "alt edit 1").ok());
        CHECK(alt->edit(nudged(alt->score(), 1, 3, 31), "alt edit 2").ok());
        CHECK(alt->undo().ok());
        mainUndo1 = svc.undoState("main").take();
        altUndo1 = svc.undoState(kAlt).take();
        CHECK(mainUndo1.canUndo() && altUndo1.canUndo() && altUndo1.canRedo());
        mainHead1 = svc.snapshot("main").value().token.str();
        altHead1 = svc.snapshot(kAlt).value().token.str();
    }
    // ---------------- session 2 ----------------
    {
        auto o = openFile(path, false);
        CHECK(o.ok());
        auto& svc = *o->service;
        // S2: undo/redo state survived closing and reopening.
        CHECK(sameUndo(svc.undoState("main").take(), mainUndo1));
        CHECK(sameUndo(svc.undoState(kAlt).take(), altUndo1));
        CHECK(svc.snapshot("main").value().token.str() == mainHead1 && svc.snapshot(kAlt).value().token.str() == altHead1);
        // S1: switches write nothing.
        const Counts before = counts(o.value()).take();
        for (const char* b : {kAlt, "main", kAlt, "main"}) {
            CHECK(switchTo(svc, b).ok());
            ++switches;
        }
        CHECK(switchTo(svc, "main").ok());  // the branch already shown
        ++switches;
        auto unknown = switchTo(svc, "no such branch");
        CHECK(!unknown.ok() && unknown.error().code == "ws.switch.unknown");
        CHECK(counts(o.value()).take() == before);
        CHECK(sameUndo(svc.undoState("main").take(), mainUndo1) && sameUndo(svc.undoState(kAlt).take(), altUndo1));
        // S3: one undo on Darker after reopening changes only Darker.
        {
            auto alt = switchTo(svc, kAlt).take();
            const auto target = *altUndo1.undoTarget;
            CHECK(alt.undo().ok());
            CHECK(svc.snapshot(kAlt).value().token.contentHash == svc.snapshotAt(target.str()).value().token.contentHash);
            CHECK(svc.snapshot("main").value().token.str() == mainHead1);
            CHECK(sameUndo(svc.undoState("main").take(), mainUndo1));
        }
        // S9: the planted writing switch is caught by the same counter (on a separate workspace file, so the journey's
        // own file stays as the real switch left it).
        {
            const std::string other = QDir(root).filePath(QStringLiteral("planted/workspace.sqlite")).toUtf8().toStdString();
            QDir(root).mkpath(QStringLiteral("planted"));
            auto c = openFile(other, true);
            CHECK(c.ok());
            auto m = DocumentBridge::attach(*c->service).take();
            CHECK(m.edit(song(), "seed").ok());
            CHECK(c->service->createBranch(kAlt, BranchKind::Alternative, "main", Actor::user()).ok());
            const Counts real = counts(c.value()).take();
            CHECK(switchTo(*c->service, kAlt).ok());
            CHECK(counts(c.value()).take() == real);
            CHECK(plantedWritingSwitch(*c->service, kAlt).ok());
            const Counts planted = counts(c.value()).take();
            CHECK(!(planted == real) && planted.summary.revisions.size() == real.summary.revisions.size() + 1);
        }
        // S4: the same note changed on both branches; the conflict table is stable across switches; staging writes nothing.
        {
            {
                auto alt = switchTo(svc, kAlt).take();  // the undo above took Darker back to the fork content
                CHECK(alt.edit(nudged(alt.score(), 1, 2, 35), "alt edit of the bass note").ok());
            }
            auto main = switchTo(svc, "main").take();
            switches += 2;
            CHECK(main.edit(nudged(main.score(), 1, 2, 50), "main edit of the bass note").ok());
            const Counts pre = counts(o.value()).take();
            auto first = stageMerge(svc, "main", kAlt, MergeScope{});
            CHECK(first.ok() && !first->conflicts.empty());
            const auto rows1 = conflictRows(first.value());
            CHECK(switchTo(svc, kAlt).ok() && switchTo(svc, "main").ok());
            switches += 2;
            auto second = stageMerge(svc, "main", kAlt, MergeScope{});
            CHECK(second.ok());
            const auto rows2 = conflictRows(second.value());
            CHECK(!rows1.empty() && sameRows(rows1, rows2));
            CHECK(counts(o.value()).take() == pre);
            mainHead1 = svc.snapshot("main").value().token.str();
        }
        // S5: restore the fork version on Darker: one new version on Darker only.
        {
            auto alt = switchTo(svc, kAlt).take();
            ++switches;
            const Counts pre = counts(o.value()).take();
            auto r = restoreVersion(alt, forkRevision, "back to the fork");
            CHECK(r.ok());
            const Counts post = counts(o.value()).take();
            CHECK(post.summary.revisions.size() == pre.summary.revisions.size() + 1);
            CHECK(svc.snapshot(kAlt).value().revision.id == r->revision);
            CHECK(svc.snapshot(kAlt).value().token.contentHash == svc.snapshotAt(forkRevision).value().token.contentHash);
            CHECK(svc.snapshot("main").value().token.str() == mainHead1);
            altHead1 = svc.snapshot(kAlt).value().token.str();
            forkRevision = r->revision.str();  // the restore version, looked up in session 3
        }
    }
    // ---------------- session 3 ----------------
    {
        auto o = openFile(path, false);
        CHECK(o.ok());
        auto& svc = *o->service;
        const std::string restoreRevision = forkRevision;
        // S6: history search after reopening finds the restore on Darker.
        {
            auto index = HistoryIndex::build(svc);
            CHECK(index.ok());
            HistoryQuery q;
            q.decision = DecisionKind::Restore;
            q.branch = kAlt;
            auto page = index->query(q);
            CHECK(page.ok());
            const auto it = std::find_if(page->entries.begin(), page->entries.end(),
                                         [&](const HistoryEntry& e) { return e.revision.str() == restoreRevision; });
            CHECK(it != page->entries.end());
            q.branch = "main";
            auto onMain = index->query(q);
            CHECK(onMain.ok());
            CHECK(std::none_of(onMain->entries.begin(), onMain->entries.end(),
                               [&](const HistoryEntry& e) { return e.revision.str() == restoreRevision; }));
        }
        // S7: an assistant candidate; staging a promotion writes nothing; promotion adds one branch only.
        std::string promotedBranch;
        {
            const auto base = svc.snapshot("main").value();
            auto saved = saveCandidate(svc, base, "bass-idea", envelopeFromScore(nudged(base.envelope.score, 1, 6, 33)).value(), "bass",
                                       "darker bass", "note 6", ProviderRef{"local-qwen", "qwen3"});
            CHECK(saved.ok());
            const Counts pre = counts(o.value()).take();
            auto staged = stagePromotion(svc, "main", saved->revision.str(), saved->hash);
            CHECK(staged.ok());
            CHECK(counts(o.value()).take() == pre);
            std::vector<std::pair<std::string, std::string>> heads;
            for (const auto& b : pre.summary.branches) heads.emplace_back(b.name, b.head);
            auto promoted = svc.promoteCandidate(PromotionRequest{saved->revision.str(), saved->hash, "Promoted bass", "", "keep", std::nullopt},
                                                 Actor::user());
            CHECK(promoted.ok());
            promotedBranch = promoted->branch.name;
            const Counts post = counts(o.value()).take();
            CHECK(post.summary.branches.size() == pre.summary.branches.size() + 1);
            CHECK(post.summary.decisions == pre.summary.decisions + 1);
            CHECK(post.summary.revisions == pre.summary.revisions);
            for (const auto& [name, head] : heads)
                for (const auto& b : post.summary.branches)
                    if (b.name == name) CHECK(b.head == head);
            CHECK(svc.snapshot(promotedBranch).value().revision.id == saved->revision);
            // An undo on the promoted alternative has no previous step: refused, nothing written.
            const Counts beforeUndo = counts(o.value()).take();
            auto pb = switchTo(svc, promotedBranch);
            CHECK(pb.ok());
            ++switches;
            CHECK(!pb->undo().ok());
            CHECK(counts(o.value()).take() == beforeUndo);
        }
        // S8: the cleanup preview writes nothing and names no version a person's branch contains.
        {
            std::set<std::string> persons;
            for (const std::string& b : {std::string("main"), std::string(kAlt), promotedBranch}) {
                auto c = contained(svc, b);
                persons.insert(c.begin(), c.end());
            }
            CHECK(persons.count(restoreRevision) == 1);
            const Counts pre = counts(o.value()).take();
            std::vector<RevisionId> eligible, all;
            {
                auto rd = o->store->read();
                CHECK(rd.ok());
                auto cands = cleanupCandidates(*rd.value());
                CHECK(cands.ok() && !cands->empty());
                for (const auto& c : cands.value()) {
                    all.push_back(c.revision);
                    if (c.eligible) eligible.push_back(c.revision);
                }
                auto plan = previewCleanup(*rd.value(), eligible.empty() ? all : eligible);
                if (eligible.empty()) {
                    CHECK(!plan.ok());  // nothing eligible: refused
                } else {
                    CHECK(plan.ok());
                    for (const auto& r : plan->revisions) CHECK(persons.count(r.str()) == 0);
                }
            }
            CHECK(counts(o.value()).take() == pre);
        }
        // S1 again in session 3.
        const Counts before = counts(o.value()).take();
        for (const std::string& b : {std::string(kAlt), std::string("main"), promotedBranch, std::string("main")}) {
            CHECK(switchTo(svc, b).ok());
            ++switches;
        }
        CHECK(counts(o.value()).take() == before);
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2968_switch_journey, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    try {
        if (journey(dir.path())) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "mg2968_switch_journey: exception: %s\n", e.what());
        return 1;
    }
    std::printf("mg2968_switch_journey: OK %d switches, 3 sessions, planted writing switch caught\n", switches);
    return 0;
}
